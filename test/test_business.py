import pytest

@pytest.fixture
def admin_headers():
    return {"X-User-Role": "admin"}

@pytest.fixture
def user_session(api_client):
    email = "buyer@test.com"
    api_client.post('/v1/register', json={
        "full_name": "Buyer",
        "email": email,
        "password": "123",
        "phone": "000"
    })
    
    resp = api_client.post('/v1/login', json={"email": email, "password": "123"})
    
    reg_resp = api_client.post('/v1/register', json={
        "full_name": "Buyer2", 
        "email": "buyer2@test.com", 
        "password": "123", 
        "phone": "999"
    })
    user_id = reg_resp.json()['id']
    return {"X-User-Id": str(user_id)}

def test_get_cakes(api_client):
    response = api_client.get('/v1/cakes')
    assert response.status_code == 200
    assert "items" in response.json()

def test_admin_add_cake(api_client, admin_headers):
    response = api_client.post('/v1/admin/cakes', headers=admin_headers, json={
        "name": "Test Cake",
        "description": "Tasty",
        "price": 100.50,
        "is_custom": False
    })
    assert response.status_code == 200
    assert response.json()["status"] == "created"

    catalog = api_client.get('/v1/cakes').json()
    assert any(c['name'] == "Test Cake" for c in catalog['items'])

def test_create_order(api_client, user_session, admin_headers):
    cake_resp = api_client.post('/v1/admin/cakes', headers=admin_headers, json={
        "name": "Order Cake",
        "description": "Desc",
        "price": 500.0,
        "is_custom": False
    })
    cake_id = cake_resp.json()['id']

    order_payload = {
        "address": "Test Street 1",
        "items": [
            {"cake_id": cake_id, "quantity": 2}
        ]
    }
    response = api_client.post('/v1/orders', headers=user_session, json=order_payload)
    assert response.status_code == 200
    assert "order_id" in response.json()

def test_get_my_orders(api_client, user_session, admin_headers):
    cake_resp = api_client.post('/v1/admin/cakes', headers=admin_headers, json={
        "name": "My Cake", "price": 100, "is_custom": False
    })
    cake_id = cake_resp.json()['id']
    
    api_client.post('/v1/orders', headers=user_session, json={
        "address": "Home",
        "items": [{"cake_id": cake_id, "quantity": 1}]
    })

    response = api_client.get('/v1/orders', headers=user_session)
    assert response.status_code == 200
    orders = response.json()['items']
    assert len(orders) > 0
    assert orders[0]['total_price'] == 100.0
    assert orders[0]['delivery']['address'] == "Home"

def test_get_profile(api_client, user_session):
    response = api_client.get('/v1/me', headers=user_session)
    assert response.status_code == 200
    data = response.json()
    assert data['full_name'] == "Buyer2"
    assert data['role'] == "customer"