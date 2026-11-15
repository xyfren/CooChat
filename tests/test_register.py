import json
from urllib.request import Request, urlopen
from uuid import uuid4

username = f"test_{uuid4().hex[:8]}"
request = Request(
    "http://127.0.0.1:8080/api/v1/auth/register",
    data=json.dumps({"username": username, "password": "testpass123"}).encode(),
    headers={"Content-Type": "application/json", "X-Request-ID": str(uuid4())},
    method="POST",
)

with urlopen(request, timeout=5) as response:
    assert response.status == 200
    assert json.load(response)["success"]["sessionToken"]
    print(f"Зарегистрировался {username}")