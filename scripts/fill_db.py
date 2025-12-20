import psycopg2
from faker import Faker
import random
from datetime import datetime, timedelta
import os

DB_HOST = os.getenv("DB_HOST", "localhost") 

DB_DSN = f"postgresql://cake_user:cake_password@{DB_HOST}:5432/cake_db"

# Инициализация Faker с русской локализацией
fake = Faker('ru_RU')

def get_conn():
    conn = psycopg2.connect(DB_DSN)
    conn.autocommit = True
    return conn

def clean_data(cursor):
    print("🧹 Очистка таблиц...")
    tables = [
        'audit_log', 'sessions', 'deliveries', 'payments', 
        'order_items', 'orders', 'cake_ingredients', 
        'ingredients', 'cakes', 'users'
    ]
    for table in tables:
        cursor.execute(f"TRUNCATE TABLE {table} RESTART IDENTITY CASCADE;")

def create_static_data(cursor):
    print("🍰 Создание меню и ингредиентов...")
    
    # 1. Ингредиенты
    ingredients = [
        ('Мука пшеничная', 'кг', 50.0, 500),
        ('Сахар', 'кг', 60.0, 400),
        ('Яйца', 'шт', 12.0, 1000),
        ('Молоко', 'л', 80.0, 200),
        ('Сливки 33%', 'л', 350.0, 100),
        ('Шоколад темный', 'кг', 800.0, 50),
        ('Клубника', 'кг', 400.0, 20),
        ('Масло сливочное', 'кг', 600.0, 80),
        ('Ваниль', 'г', 10.0, 500),
        ('Разрыхлитель', 'пачка', 15.0, 200)
    ]
    
    ing_ids = []
    for ing in ingredients:
        cursor.execute(
            "INSERT INTO ingredients (name, unit, cost_per_unit, stock_qty) VALUES (%s, %s, %s, %s) RETURNING id",
            ing
        )
        ing_ids.append(cursor.fetchone()[0])

    # 2. Торты
    cakes_data = [
        ('Наполеон', 'Классический слоеный', 1200.00, False),
        ('Медовик', 'Домашний медовый', 1100.00, False),
        ('Красный бархат', 'Бисквит с чиз-кремом', 1450.00, False),
        ('Чизкейк Нью-Йорк', 'Классический', 1600.00, False),
        ('Три шоколада', 'Муссовый', 1800.00, False),
        ('Кастомный торт', 'Сборка на заказ', 2500.00, True)
    ]
    
    cake_ids = []
    for cake in cakes_data:
        cursor.execute(
            "INSERT INTO cakes (name, description, price, is_custom) VALUES (%s, %s, %s, %s) RETURNING id",
            cake
        )
        cake_ids.append(cursor.fetchone()[0])
        
    return cake_ids

def create_users(cursor, count=1000):
    print(f"👥 Генерация {count} пользователей...")
    
    # 1. Админ и Персонал
    special_users = [
        ('Администратор', 'admin@cake.ru', '+79000000000', 'admin'),
        ('Иван Курьер', 'courier1@cake.ru', '+79000000001', 'delivery'),
        ('Петр Курьер', 'courier2@cake.ru', '+79000000002', 'delivery')
    ]
    
    for name, email, phone, role in special_users:
        cursor.execute(
            """
            INSERT INTO users (full_name, email, phone, role, password_hash) 
            VALUES (%s, %s, %s, %s, crypt('secret', gen_salt('bf')))
            """,
            (name, email, phone, role)
        )

    # 2. Обычные клиенты
    user_ids = []
    # Batch insert для скорости (по 100 штук)
    batch_size = 100
    for i in range(0, count, batch_size):
        args_str = []
        current_batch_params = []
        for _ in range(batch_size):
            profile = fake.simple_profile()
            phone = f"+7{fake.msisdn()[3:]}" # Российский формат
            
            # (name, email, phone, role, password)
            current_batch_params.extend([
                profile['name'], 
                profile['mail'], 
                phone, 
                'customer', 
                '123456'
            ])
            # Используем crypt внутри values
            args_str.append("(%s, %s, %s, %s, crypt(%s, gen_salt('bf')))")
        
        query = "INSERT INTO users (full_name, email, phone, role, password_hash) VALUES " + ",".join(args_str) + " RETURNING id"
        cursor.execute(query, current_batch_params)
        user_ids.extend([row[0] for row in cursor.fetchall()])
        
    return user_ids

def create_orders(cursor, user_ids, cake_ids, count=5000):
    print(f"📦 Генерация {count} заказов (это займет время)...")
    
    statuses = ['created', 'in_progress', 'ready', 'delivered', 'cancelled']
    
    for _ in range(count):
        user_id = random.choice(user_ids)
        status = random.choices(statuses, weights=[5, 10, 10, 60, 15], k=1)[0]
        
        # Случайная дата за последний год
        created_at = fake.date_time_between(start_date='-1y', end_date='now')
        
        # 1. Создаем заказ
        cursor.execute(
            "INSERT INTO orders (user_id, status, created_at) VALUES (%s, %s, %s) RETURNING id",
            (user_id, status, created_at)
        )
        order_id = cursor.fetchone()[0]
        
        # 2. Добавляем позиции (1-3 торта)
        num_items = random.randint(1, 3)
        current_cakes = random.sample(cake_ids, num_items)
        
        for cake_id in current_cakes:
            # Получаем цену торта
            cursor.execute("SELECT price FROM cakes WHERE id = %s", (cake_id,))
            price = cursor.fetchone()[0]
            
            cursor.execute(
                "INSERT INTO order_items (order_id, cake_id, quantity, price) VALUES (%s, %s, %s, %s)",
                (order_id, cake_id, random.randint(1, 2), price)
            )
            
        # 3. Доставка (если delivered)
        if status == 'delivered':
            cursor.execute(
                "INSERT INTO deliveries (order_id, address, delivered_at) VALUES (%s, %s, %s)",
                (order_id, fake.address(), created_at + timedelta(hours=random.randint(1, 24)))
            )

def create_sessions(cursor, user_ids, count=3000):
    print(f"🔑 Генерация {count} сессий...")
    for _ in range(count):
        uid = random.choice(user_ids)
        cursor.execute(
            """
            INSERT INTO sessions (user_id, refresh_token, user_agent, ip_address, expires_at)
            VALUES (%s, gen_random_uuid()::text, %s, %s, NOW() + interval '30 days')
            """,
            (uid, fake.user_agent(), fake.ipv4())
        )

def main():
    conn = get_conn()
    cursor = conn.cursor()
    
    try:
        clean_data(cursor)
        cake_ids = create_static_data(cursor)
        user_ids = create_users(cursor, 1000) # 1000 юзеров
        create_orders(cursor, user_ids, cake_ids, 5000) # 5000 заказов
        create_sessions(cursor, user_ids, 2000) # 2000 сессий
        
        print("✅ База данных успешно наполнена!")
        
    except Exception as e:
        print(f"❌ Ошибка: {e}")
    finally:
        cursor.close()
        conn.close()

if __name__ == "__main__":
    main()