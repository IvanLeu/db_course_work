def test_register_success(api_client):
    response = api_client.post('/v1/register', json={
        "full_name": "Test User",
        "email": "test@example.com",
        "password": "password123",
        "phone": "89000000000"
    })
    assert response.status_code == 200
    data = response.json()
    assert "id" in data
    assert data["status"] == "created"

def test_register_conflict(api_client):
    payload = {
        "full_name": "Test User",
        "email": "duplicate@example.com",
        "password": "123",
        "phone": "89001112233"
    }
    api_client.post('/v1/register', json=payload)
    
    response = api_client.post('/v1/register', json=payload)
    assert response.status_code == 409 # Conflict

def test_login_success(api_client):
    email = "login@test.com"
    password = "secret_password"
    api_client.post('/v1/register', json={
        "full_name": "Login User",
        "email": email,
        "password": password,
        "phone": "777"
    })

    response = api_client.post('/v1/login', json={
        "email": email,
        "password": password
    })
    assert response.status_code == 200
    data = response.json()
    assert "token" in data
    assert len(data["token"]) > 0

def test_login_fail(api_client):
    response = api_client.post('/v1/login', json={
        "email": "wrong@test.com",
        "password": "wrong"
    })
    assert response.status_code == 401