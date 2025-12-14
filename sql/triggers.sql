CREATE OR REPLACE FUNCTION update_timestamp_func()
RETURNS TRIGGER AS $$
BEGIN
   NEW.updated_at = now();
   RETURN NEW;
END;
$$ LANGUAGE plpgsql;

CREATE TRIGGER trg_ingredients_updated_at
BEFORE UPDATE ON ingredients
FOR EACH ROW
EXECUTE FUNCTION update_timestamp_func();


CREATE OR REPLACE FUNCTION log_audit_func()
RETURNS TRIGGER AS $$
DECLARE
    v_old_data JSONB;
    v_new_data JSONB;
BEGIN
    IF (TG_OP = 'DELETE') THEN
        v_old_data := to_jsonb(OLD);
        v_new_data := NULL;
    ELSIF (TG_OP = 'INSERT') THEN
        v_old_data := NULL;
        v_new_data := to_jsonb(NEW);
    ELSE
        v_old_data := to_jsonb(OLD);
        v_new_data := to_jsonb(NEW);
    END IF;

    INSERT INTO audit_log (table_name, operation, old_data, new_data)
    VALUES (TG_TABLE_NAME::TEXT, TG_OP, v_old_data, v_new_data);

    RETURN NULL;
END;
$$ LANGUAGE plpgsql;

CREATE TRIGGER trg_audit_users
AFTER INSERT OR UPDATE OR DELETE ON users
FOR EACH ROW EXECUTE FUNCTION log_audit_func();

CREATE TRIGGER trg_audit_orders
AFTER INSERT OR UPDATE OR DELETE ON orders
FOR EACH ROW EXECUTE FUNCTION log_audit_func();

CREATE TRIGGER trg_audit_ingredients
AFTER INSERT OR UPDATE OR DELETE ON ingredients
FOR EACH ROW EXECUTE FUNCTION log_audit_func();

CREATE TRIGGER trg_audit_cakes
AFTER INSERT OR UPDATE OR DELETE ON cakes
FOR EACH ROW EXECUTE FUNCTION log_audit_func();

CREATE OR REPLACE FUNCTION recount_order_total_func()
RETURNS TRIGGER AS $$
DECLARE
    v_order_id BIGINT;
BEGIN
    IF (TG_OP = 'DELETE') THEN
        v_order_id := OLD.order_id;
    ELSE
        v_order_id := NEW.order_id;
    END IF;

    UPDATE orders
    SET total_price = (
        SELECT COALESCE(SUM(price * quantity), 0)
        FROM order_items
        WHERE order_id = v_order_id
    )
    WHERE id = v_order_id;

    RETURN NULL;
END;
$$ LANGUAGE plpgsql;

CREATE TRIGGER trg_recount_total
AFTER INSERT OR UPDATE OR DELETE ON order_items
FOR EACH ROW
EXECUTE FUNCTION recount_order_total_func();

CREATE OR REPLACE FUNCTION check_order_status_func()
RETURNS TRIGGER AS $$
BEGIN
    IF NEW.status = 'delivered' AND OLD.status != 'delivered' THEN
        IF NOT EXISTS (
            SELECT 1 FROM deliveries 
            WHERE order_id = NEW.id 
            AND delivered_at IS NOT NULL
        ) THEN
            RAISE EXCEPTION 'Нельзя закрыть заказ как "delivered", пока не проставлено время доставки в таблице deliveries.';
        END IF;
    END IF;
    RETURN NEW;
END;
$$ LANGUAGE plpgsql;

CREATE TRIGGER trg_check_order_completion
BEFORE UPDATE ON orders
FOR EACH ROW
EXECUTE FUNCTION check_order_status_func();