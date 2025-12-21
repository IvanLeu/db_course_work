CREATE OR REPLACE VIEW view_orders_extended AS
SELECT 
    o.id, 
    o.user_id,
    o.status, 
    o.total_price, 
    o.created_at,
    d.address AS delivery_address,
    d.tracking_code,
    p.status AS payment_status,
    p.method AS payment_method
FROM orders o
LEFT JOIN deliveries d ON o.id = d.order_id
LEFT JOIN payments p ON o.id = p.order_id;

CREATE OR REPLACE VIEW view_analytics_monthly_revenue AS
SELECT 
    to_char(created_at, 'YYYY-MM') as month,
    COUNT(id) as orders_count,
    COALESCE(SUM(total_price), 0) as total_revenue
FROM orders
WHERE status != 'cancelled'
GROUP BY 1
ORDER BY 1 DESC;

CREATE OR REPLACE VIEW view_analytics_top_products AS
SELECT 
    c.name,
    SUM(oi.quantity) as total_sold,
    SUM(oi.price * oi.quantity) as revenue_generated
FROM order_items oi
JOIN cakes c ON oi.cake_id = c.id
GROUP BY c.name
ORDER BY total_sold DESC;