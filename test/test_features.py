import pytest

@pytest.fixture
def admin_headers():
    return {"X-User-Role": "admin", "X-User-Id": "1"}

@pytest.fixture
def user_headers(api_client):
    resp = api_client.post('/v1/register', json={
        "full_name": "Test Feature User", 
        "email": "feature@test.com", 
        "password": "123", 
        "phone": "555555"
    })
    user_id = resp.json()['id']
    return {"X-User-Id": str(user_id), "X-User-Role": "customer"}

def test_warehouse_batch_import(api_client):
    payload = [
        {"name": "Good Sugar", "unit": "kg", "cost": 100.0, "quantity": 50},
        {"name": "Bad Sugar", "unit": "kg", "cost": -10.0, "quantity": 50},
        {"name": "Good Sugar", "unit": "kg", "cost": 120.0, "quantity": 10} 
    ]
    
    response = api_client.post('/v1/batch/ingredients', json=payload)
    assert response.status_code == 200
    
    data = response.json()
    assert data["processed_total"] == 3
    assert data["success_count"] == 2
    
    assert len(data["errors"]) == 1
    assert data["errors"][0]["item_name"] == "Bad Sugar"

def test_cancel_order(api_client, user_headers, admin_headers):
    cake_resp = api_client.post('/v1/admin/cakes', headers=admin_headers, json={
        "name": "Cancel Cake", "price": 100, "is_custom": False
    })
    cake_id = cake_resp.json()['id']
    
    order_resp = api_client.post('/v1/orders', headers=user_headers, json={
        "address": "Home",
        "items": [{"cake_id": cake_id, "quantity": 1}]
    })
    order_id = order_resp.json()['order_id']
    
    cancel_resp = api_client.post(f'/v1/orders/{order_id}/cancel', headers=user_headers)
    assert cancel_resp.status_code == 200
    assert cancel_resp.json()['status'] == "cancelled"
    
    history_resp = api_client.get('/v1/orders', headers=user_headers)
    my_order = next(o for o in history_resp.json()['items'] if o['id'] == order_id)
    assert my_order['status'] == "cancelled"

def test_cancel_foreign_order(api_client, admin_headers):
    u1_headers = {"X-User-Id": "100"}
    u2_headers = {"X-User-Id": "200"}
    
    c_resp = api_client.post('/v1/admin/cakes', headers=admin_headers, json={
        "name": "C2", "price": 10, "is_custom": False
    })
    c_id = c_resp.json()['id']
    
    o_resp = api_client.post('/v1/orders', headers=u1_headers, json={
        "address": "A", "items": [{"cake_id": c_id, "quantity": 1}]
    })
    o_id = o_resp.json()['order_id']
    
    fail_resp = api_client.post(f'/v1/orders/{o_id}/cancel', headers=u2_headers)
    assert fail_resp.status_code in [404, 409] 

def test_admin_access_control(api_client, user_headers):
    response = api_client.post('/v1/admin/cakes', headers=user_headers, json={
        "name": "Hacked Cake", "price": 0
    })
    
    ana_resp = api_client.get('/v1/admin/analytics', headers=user_headers)
    assert ana_resp.status_code == 403
    
    admin_h = {"X-User-Role": "admin"}
    ana_ok = api_client.get('/v1/admin/analytics', headers=admin_h)
    assert ana_ok.status_code == 200
    assert "monthly_revenue" in ana_ok.json()