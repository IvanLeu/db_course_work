CREATE INDEX idx_orders_user_id ON orders(user_id);
CREATE INDEX idx_order_items_order_id ON order_items(order_id);
CREATE INDEX idx_cake_ingredients_ingredient_id ON cake_ingredients(ingredient_id);
CREATE INDEX idx_sessions_user_id ON sessions(user_id);
CREATE INDEX idx_deliveries_order_id ON deliveries(order_id);

CREATE INDEX idx_orders_active_status ON orders(status) 
WHERE status NOT IN ('delivered', 'cancelled');

CREATE INDEX idx_sessions_token ON sessions(refresh_token);
CREATE INDEX idx_sessions_expires_at ON sessions(expires_at);

CREATE INDEX idx_cakes_price ON cakes(price);

CREATE INDEX idx_audit_log_table_date ON audit_log(table_name, changed_at DESC);

CREATE INDEX idx_ingredients_low_stock ON ingredients(stock_qty) 
WHERE stock_qty < 50;

CREATE INDEX idx_users_full_name ON users(full_name);