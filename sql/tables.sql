CREATE EXTENSION IF NOT EXISTS "pgcrypto";

CREATE TABLE users (
    id          BIGSERIAL PRIMARY KEY,
    full_name   TEXT NOT NULL,
    email       TEXT UNIQUE NOT NULL,
    password_hash TEXT NOT NULL,
    phone       TEXT UNIQUE,
    role        TEXT NOT NULL DEFAULT 'customer' CHECK (role IN ('admin', 'delivery', 'customer')),
    created_at  TIMESTAMP NOT NULL DEFAULT now()
);

CREATE TABLE cakes (
    id          BIGSERIAL PRIMARY KEY,
    name        TEXT NOT NULL UNIQUE,
    description TEXT,
    price       NUMERIC(10,2) NOT NULL CHECK (price > 0),
    is_custom   BOOLEAN NOT NULL DEFAULT false
);

CREATE TABLE ingredients (
    id            BIGSERIAL PRIMARY KEY,
    name          TEXT NOT NULL UNIQUE,
    unit          TEXT NOT NULL,
    cost_per_unit NUMERIC(10,2) NOT NULL CHECK (cost_per_unit > 0),
    stock_qty     INTEGER NOT NULL DEFAULT 0 CHECK (stock_qty >= 0),
    updated_at    TIMESTAMP DEFAULT now()                          
);

CREATE TABLE cake_ingredients (
    cake_id       BIGINT NOT NULL REFERENCES cakes(id) ON DELETE CASCADE,
    ingredient_id BIGINT NOT NULL REFERENCES ingredients(id),
    amount        NUMERIC(10,3) NOT NULL CHECK (amount > 0),
    is_main       BOOLEAN DEFAULT true,               
    notes         TEXT,                               
    PRIMARY KEY (cake_id, ingredient_id)
);

CREATE TABLE orders (
    id            BIGSERIAL PRIMARY KEY,
    user_id       BIGINT NOT NULL REFERENCES users(id),
    status        TEXT NOT NULL CHECK (
        status IN ('created','in_progress','ready','delivered','cancelled')
    ),
    total_price   NUMERIC(10,2) DEFAULT 0,
    created_at    TIMESTAMP NOT NULL DEFAULT now()
);

CREATE TABLE order_items (
    id        BIGSERIAL PRIMARY KEY,
    order_id  BIGINT NOT NULL REFERENCES orders(id) ON DELETE CASCADE,
    cake_id   BIGINT NOT NULL REFERENCES cakes(id),
    quantity  INTEGER NOT NULL CHECK (quantity > 0),
    price     NUMERIC(10,2) NOT NULL CHECK (price > 0)
);

CREATE TABLE payments (
    id        BIGSERIAL PRIMARY KEY,
    order_id  BIGINT UNIQUE NOT NULL REFERENCES orders(id) ON DELETE CASCADE,
    method    TEXT NOT NULL CHECK (method IN ('cash','card','online')),
    status    TEXT NOT NULL CHECK (status IN ('pending','paid','failed')),
    paid_at  TIMESTAMP
);

CREATE TABLE deliveries (
    id           BIGSERIAL PRIMARY KEY,
    order_id     BIGINT UNIQUE NOT NULL REFERENCES orders(id) ON DELETE CASCADE,
    address      TEXT NOT NULL,
    courier_id BIGINT REFERENCES users(id),
    tracking_code UUID DEFAULT gen_random_uuid(),     
    delivered_at TIMESTAMP
);

CREATE TABLE audit_log (
    id          BIGSERIAL PRIMARY KEY,
    table_name  TEXT NOT NULL,
    operation   TEXT NOT NULL CHECK (operation IN ('INSERT','UPDATE','DELETE')),
    old_data    JSONB,
    new_data    JSONB,
    changed_at  TIMESTAMP NOT NULL DEFAULT now()
);

CREATE TABLE sessions (
    id            UUID PRIMARY KEY DEFAULT gen_random_uuid(),
    user_id       BIGINT NOT NULL REFERENCES users(id) ON DELETE CASCADE,
    refresh_token TEXT NOT NULL,                              
    user_agent    TEXT,                                       
    ip_address    INET,                                       
    is_active     BOOLEAN DEFAULT true,                       
    expires_at    TIMESTAMP NOT NULL,                         
    created_at    TIMESTAMP NOT NULL DEFAULT now()
);