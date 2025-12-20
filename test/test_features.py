import pytest
import uuid

@pytest.fixture
def admin_headers():
    return {"X-User-Role": "admin", "X-User-Id": "1"}

@pytest.fixture
async def user_headers(api_client):
    rnd = uuid.uuid4().hex[:8]
    
    resp = await api_client.post('/v1/register', json={
        "full_name": "Feature User", 
        "email": f"feature_{rnd}@test.com",
        "password": "123", 
        "phone": f"555{rnd}"
    })
    
    assert resp.status_code == 200, f"Register failed: {resp.text}"
    
    user_id = resp.json()['id']
    return {"X-User-Id": str(user_id), "X-User-Role": "customer"}

async def test_warehouse_batch_import(api_client):
    payload = [
        {"name": "Good Sugar", "unit": "kg", "cost": 100.0, "quantity": 50},
        {"name": "Bad Sugar", "unit": "kg", "cost": -10.0, "quantity": 50},
        {"name": "Good Sugar", "unit": "kg", "cost": 120.0, "quantity": 10} 
    ]
    
    response = await api_client.post('/v1/batch/ingredients', json=payload)
    assert response.status_code == 200
    
    data = response.json()
    assert data["processed_total"] == 3
    assert data["success_count"] == 2
    assert len(data["errors"]) == 1

async def test_cancel_order(api_client, user_headers, admin_headers):
    cake_resp = await api_client.post('/v1/admin/cakes', headers=admin_headers, json={
        "name": "Cancel Cake", "price": 100.0, "description": "d", "is_custom": False
    })
    cake_id = cake_resp.json()['id']
    
    order_resp = await api_client.post('/v1/orders', headers=user_headers, json={
        "address": "Home",
        "items": [{"cake_id": cake_id, "quantity": 1}]
    })
    order_id = order_resp.json()['order_id']
    
    cancel_resp = await api_client.post(f'/v1/orders/{order_id}/cancel', headers=user_headers)
    assert cancel_resp.status_code == 200
    
    history_resp = await api_client.get('/v1/orders', headers=user_headers)
    items = history_resp.json()['items']
    my_order = next(o for o in items if o['id'] == order_id)
    assert my_order['status'] == 'cancelled'

async def test_cancel_foreign_order(api_client, admin_headers):
    u1_resp = await api_client.post('/v1/register', json={"full_name":"U1","email":"u1@mail.com","password":"1234","phone":"+79994455101"})
    u2_resp = await api_client.post('/v1/register', json={"full_name":"U2","email":"u2@mail.com","password":"1234","phone":"+79994455102"})
    
    h1 = {"X-User-Id": str(u1_resp.json()['id'])}
    h2 = {"X-User-Id": str(u2_resp.json()['id'])}
    
    c_resp = await api_client.post('/v1/admin/cakes', headers=admin_headers, json={
        "name": "C2", "price": 10.0, "description":"d", "is_custom": False
    })
    c_id = c_resp.json()['id']
    
    o_resp = await api_client.post('/v1/orders', headers=h1, json={
        "address": "A", "items": [{"cake_id": c_id, "quantity": 1}]
    })
    o_id = o_resp.json()['order_id']
    
    fail_resp = await api_client.post(f'/v1/orders/{o_id}/cancel', headers=h2)
    assert fail_resp.status_code == 409

async def test_admin_access_control(api_client, user_headers):
    response = await api_client.post('/v1/admin/cakes', headers=user_headers, json={
        "name": "Hacked Cake", "price": 0.0
    })
    
    ana_resp = await api_client.get('/v1/admin/analytics', headers=user_headers)
    assert ana_resp.status_code == 403