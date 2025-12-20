TRUNCATE audit_log, sessions, deliveries, payments, order_items, orders, cake_ingredients, ingredients, cakes, users RESTART IDENTITY CASCADE;

INSERT INTO ingredients (name, unit, cost_per_unit, stock_qty) VALUES
('Мука пшеничная высший сорт', 'кг', 45.50, 500),
('Сахар-песок', 'кг', 60.00, 400),
('Яйцо куриное (C0)', 'шт', 12.00, 1000),
('Молоко 3.2%', 'л', 80.00, 200),
('Сливки 33%', 'л', 350.00, 100),
('Шоколад темный бельгийский', 'кг', 800.00, 50),
('Клубника свежая', 'кг', 400.00, 20),
('Масло сливочное 82.5%', 'кг', 600.00, 80),
('Ванильный экстракт', 'мл', 500.00, 10),
('Разрыхлитель теста', 'пачка', 15.00, 200);

INSERT INTO cakes (name, description, price, is_custom) VALUES
('Наполеон', 'Классический торт из слоеного теста с заварным кремом', 1200.00, false),
('Медовик', 'Тонкие медовые коржи со сметанным кремом', 1100.00, false),
('Красный бархат', 'Яркий бисквит с нотками какао и кремом чиз', 1450.00, false),
('Чизкейк Нью-Йорк', 'Классический сырный десерт на песочной основе', 1600.00, false),
('Три шоколада', 'Муссовый торт из белого, молочного и темного шоколада', 1800.00, false),
('Кастомный конструктор', 'Торт собранный по желанию клиента', 2000.00, true);


INSERT INTO cake_ingredients (cake_id, ingredient_id, amount, notes) VALUES
(1, 1, 0.500, 'Просяеять дважды'),
(1, 3, 4.000, 'Только желтки'),
(1, 4, 0.200, 'Теплое молоко'),
(1, 8, 0.250, 'Охлажденное');


INSERT INTO users (full_name, email, password_hash, phone, role) VALUES
('Администратор Системы', 'admin@cake-shop.ru', crypt('secret', gen_salt('bf')), '+79990000000', 'admin'),
('Туктумбек Исмаилмагомедов', 'delivery1@cake-shop.ru', crypt('secret', gen_salt('bf')), '+79990000001', 'delivery'),
('Петр Афанасьевич', 'delivery2@cake-shop.ru', crypt('secret', gen_salt('bf')), '+79990000002', 'delivery');

INSERT INTO users (full_name, email, password_hash, phone, role)
SELECT 
    'Клиент №' || i, 
    'client_' || i || '@example.com', 
    crypt('123456', gen_salt('bf')),
    '+7900' || LPAD(i::text, 7, '0'),
    'customer'
FROM generate_series(1, 1000) AS i;


INSERT INTO orders (user_id, status, created_at)
SELECT
    (SELECT id FROM users ORDER BY random() LIMIT 1),
    (ARRAY['created', 'in_progress', 'ready', 'delivered', 'cancelled'])[floor(random() * 5 + 1)],
    NOW() - (random() * (INTERVAL '365 days'))
FROM generate_series(1, 5000) AS i;

INSERT INTO order_items (order_id, cake_id, quantity, price)
SELECT
    o.id,
    c.id,
    floor(random() * 2 + 1)::int,
    c.price
FROM orders o
CROSS JOIN LATERAL (
    SELECT id, price FROM cakes ORDER BY random() LIMIT 1
) c;


INSERT INTO payments (order_id, method, status, paid_at)
SELECT 
    id,
    (ARRAY['cash', 'card', 'online'])[floor(random() * 3 + 1)],
    'paid',
    created_at + (INTERVAL '10 minutes')
FROM orders
WHERE status IN ('in_progress', 'ready', 'delivered');

INSERT INTO deliveries (order_id, address, courier_id, delivered_at)
SELECT 
    id,
    'Улица Строителей, д. ' || floor(random() * 100 + 1),
    (SELECT id FROM users WHERE role = 'delivery' ORDER BY random() LIMIT 1),
    created_at + (INTERVAL '2 hours')
FROM orders
WHERE status = 'delivered';


INSERT INTO sessions (user_id, refresh_token, user_agent, ip_address, expires_at)
SELECT
    (SELECT id FROM users ORDER BY random() LIMIT 1),
    md5(random()::text),
    (ARRAY['Mozilla/5.0 (Windows)', 'Mozilla/5.0 (iPhone)', 'Chrome/120'])[floor(random() * 3 + 1)],
    ('192.168.' || floor(random()*255) || '.' || floor(random()*255))::inet,
    NOW() + (INTERVAL '30 days')
FROM generate_series(1, 3000) AS i;