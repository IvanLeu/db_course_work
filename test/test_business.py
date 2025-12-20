import pytest
import uuid

@pytest.fixture
def admin_headers():
    return {"X-User-Role": "admin", "X-User-Id": "1"}

@pytest.fixture
async def user_session(api_client):
    import uuid
    rnd = str(uuid.uuid4())[:8]
    email = f"buyer_{rnd}@test.com"
    
    resp = await api_client.post('/v1/register', json={
        "full_name": "Buyer",
        "email": email,
        "password": "123",
        "phone": f"8{rnd}"
    })
    
    assert resp.status_code == 200, f"Register failed: {resp.text}"
    user_id = resp.json()['id']
    return {"X-User-Id": str(user_id), "X-User-Role": "customer"}

async def test_get_cakes(api_client):
    response = await api_client.get('/v1/cakes')
    assert response.status_code == 200
    assert "items" in response.json()

async def test_admin_add_cake(api_client, admin_headers):
    response = await api_client.post('/v1/admin/cakes', headers=admin_headers, json={
        "name": "Test Cake Async",
        "description": "Tasty",
        "price": 100.50,
        "is_custom": False
    })
    assert response.status_code == 200
    assert response.json()["status"] == "created"

async def test_create_order(api_client, user_session, admin_headers):
    unique_cake_name = f"Order Cake {uuid.uuid4().hex[:8]}"

    cake_resp = await api_client.post('/v1/admin/cakes', headers=admin_headers, json={
        "name": unique_cake_name,
        "description": "Desc",
        "price": 500.0,
        "is_custom": False
    })

    assert cake_resp.status_code == 200, f"Failed to create cake: {cake_resp.text}"

    cake_id = cake_resp.json()['id']

    order_payload = {
        "address": "Test Street 1",
        "items": [
            {"cake_id": cake_id, "quantity": 2}
        ]
    }
    response = await api_client.post('/v1/orders', headers=user_session, json=order_payload)
    assert response.status_code == 200, f"Failed to create order: {response.text}"
    assert "order_id" in response.json()

async def test_get_my_orders(api_client, user_session, admin_headers):
    cake_resp = await api_client.post('/v1/admin/cakes', headers=admin_headers, json={
        "name": "My Cake", "price": 100.0, "description": "d", "is_custom": False
    })
    cake_id = cake_resp.json()['id']
    
    await api_client.post('/v1/orders', headers=user_session, json={
        "address": "Home",
        "items": [{"cake_id": cake_id, "quantity": 1}]
    })

    response = await api_client.get('/v1/orders', headers=user_session)
    assert response.status_code == 200
    orders = response.json()['items']
    assert len(orders) > 0
    assert orders[0]['total_price'] == 100.0

async def test_get_profile(api_client, user_session):
    response = await api_client.get('/v1/profile', headers=user_session)
    assert response.status_code == 200
    data = response.json()
    assert data['full_name'] == "Buyer"