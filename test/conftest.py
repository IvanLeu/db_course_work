import pytest
import psycopg2
import requests
from urllib.parse import urljoin

SERVICE_URL = 'http://localhost:8080'
DB_DSN = "postgresql://cake_user:cake_password@localhost:5432/cake_db"

@pytest.fixture(scope='session')
def pg_cursor():
    conn = psycopg2.connect(DB_DSN)
    conn.autocommit = True
    cursor = conn.cursor()
    yield cursor
    cursor.close()
    conn.close()

@pytest.fixture(autouse=True)
def clean_db(pg_cursor):
    tables = [
        'order_items', 'deliveries', 'payments', 
        'orders', 'sessions', 'users', 'cake_ingredients'
    ]

    for table in tables:
        pg_cursor.execute(f"TRUNCATE TABLE {table} RESTART IDENTITY CASCADE;")

@pytest.fixture
def api_client():
    class Client:
        def post(self, path, json=None, headers=None):
            url = urljoin(SERVICE_URL, path)
            return requests.post(url, json=json, headers=headers)

        def get(self, path, headers=None):
            url = urljoin(SERVICE_URL, path)
            return requests.get(url, headers=headers)
            
        def delete(self, path, headers=None):
             url = urljoin(SERVICE_URL, path)
             return requests.delete(url, headers=headers)

    return Client()