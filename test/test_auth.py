import pytest

async def test_register_success(api_client):
    response = await api_client.post('/v1/register', json={
        "full_name": "Test User",
        "email": "test_auth_1@example.com",
        "password": "password123",
        "phone": "89000000001"
    })
    assert response.status_code == 200
    data = response.json()
    assert "id" in data
    assert data["status"] == "created"

async def test_register_conflict(api_client):
    payload = {
        "full_name": "Test User",
        "email": "duplicate@example.com",
        "password": "123",
        "phone": "89001112233"
    }
    await api_client.post('/v1/register', json=payload)
    
    response = await api_client.post('/v1/register', json=payload)
    assert response.status_code == 409

async def test_login_success(api_client):
    email = "login_success@test.com"
    password = "secret_password"
    
    await api_client.post('/v1/register', json={
        "full_name": "Login User",
        "email": email,
        "password": password,
        "phone": "77700000000"
    })

    response = await api_client.post('/v1/login', json={
        "email": email,
        "password": password
    })
    assert response.status_code == 200
    data = response.json()
    assert "token" in data

async def test_login_fail(api_client):
    response = await api_client.post('/v1/login', json={
        "email": "wrong@test.com",
        "password": "wrong"
    })
    assert response.status_code == 401