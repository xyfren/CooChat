import json
import os
from urllib.request import Request, urlopen
from uuid import uuid4


base_url = os.environ.get("COOCHAT_URL", "http://127.0.0.1:8080").rstrip("/")

def post(path, payload, token=""):
    headers = {"Content-Type": "application/json", "X-Request-ID": str(uuid4())}
    if token:
        headers["Authorization"] = "Bearer " + token
    data = json.dumps(payload, ensure_ascii=False).encode()
    with urlopen(Request(base_url + path, data=data, headers=headers), timeout=10) as response:
        assert response.status == 200
        return json.load(response)["success"]


token = post("/api/v1/auth/register", {
    "username": "analyze_" + uuid4().hex[:16], "password": "testpass123",
})["sessionToken"]

body = "Почта: test@example.com. Телефон: +7 916 123-45-67. Authorization: Bearer abcDEF123._-"
result = post("/api/v1/messages/analyze", {"body": body}, token)
expected = {
    "EMAIL_ADDRESS": "test@example.com",
    "PHONE_NUMBER": "+7 916 123-45-67",
    "TOKEN": "abcDEF123._-",
}

assert set(result) == {"offsetUnit", "findings"}, result
assert result["offsetUnit"] == "unicodeCodePoints", result
assert {finding["entityType"] for finding in result["findings"]} == set(expected), result
for finding in result["findings"]:
    assert 0 <= finding["start"] < finding["end"] <= len(body), finding
    assert body[finding["start"]:finding["end"]] == expected[finding["entityType"]], finding

print("Анализ сообщения: почта, телефон и токен — OK")
