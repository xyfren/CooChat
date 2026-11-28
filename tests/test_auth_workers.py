# Нужен свежезапущенный тестовый сервер: проверка укладывается в лимит 10 входов в минуту
import json
import os
import threading
from concurrent.futures import ThreadPoolExecutor
from time import perf_counter
from urllib.error import HTTPError
from urllib.request import Request, urlopen
from uuid import uuid4

base_url = os.environ.get("COOCHAT_URL", "http://127.0.0.1:8080")


def request(path, body=None, token=""):
    headers = {"Content-Type": "application/json", "X-Request-ID": str(uuid4())}
    if token:
        headers["Authorization"] = "Bearer " + token
    data = json.dumps(body).encode() if body is not None else None
    try:
        response = urlopen(Request(base_url + path, data, headers), timeout=15)
    except HTTPError as error:
        response = error
    with response:
        return response.status, json.load(response)


credentials = {"username": "argon_" + uuid4().hex[:20], "password": "testpass123"}
status, registered = request("/api/v1/auth/register", credentials)
assert status == 200, registered
original_token = registered["success"]["sessionToken"]

attempts = [
    ("valid", credentials),
    ("wrong_password", {**credentials, "password": "incorrect-pass123"}),
    ("unknown_user", {**credentials, "username": "missing_" + uuid4().hex[:20]}),
] * 3
barrier = threading.Barrier(len(attempts))
health_latencies = []
health_errors = []
stop_sampling = threading.Event()


def login(attempt):
    kind, body = attempt
    barrier.wait(timeout=10)
    status, result = request("/api/v1/auth/login", body)
    return kind, status, result


def sample_health():
    try:
        while not stop_sampling.is_set():
            started = perf_counter()
            with urlopen(base_url + "/healthz", timeout=5) as response:
                assert response.status == 200
                response.read()
            health_latencies.append((perf_counter() - started) * 1000)
            stop_sampling.wait(0.005)
    except Exception as error:
        health_errors.append(error)


sampler = threading.Thread(target=sample_health)
sampler.start()
try:
    with ThreadPoolExecutor(max_workers=len(attempts)) as pool:
        results = list(pool.map(login, attempts))
finally:
    stop_sampling.set()
    sampler.join(timeout=6)

accepted = {"valid": 0, "wrong_password": 0, "unknown_user": 0}
busy = 0
for kind, status, result in results:
    if status == 503:
        assert result["error"]["type"] == "SERVICE_UNAVAILABLE", result
        busy += 1
        continue
    accepted[kind] += 1
    if kind == "valid":
        assert status == 200, result
        assert request("/api/v1/users/me", token=result["success"]["sessionToken"])[0] == 200
    else:
        assert status == 401 and result["error"]["type"] == "INVALID_CREDENTIALS", result

assert all(accepted.values()), accepted
assert busy > 0, "Параллельные входы должны заполнить ограниченную очередь Argon2"
assert health_latencies and not sampler.is_alive()
assert not health_errors, health_errors
assert request("/api/v1/users/me", token=original_token)[0] == 200

# После завершения задач очередь снова принимает входы
status, logged_in = request("/api/v1/auth/login", credentials)
assert status == 200, logged_in
assert request("/api/v1/users/me", token=logged_in["success"]["sessionToken"])[0] == 200
print(f"Argon2: вход и регистрация работают, перегрузка дала {busy} ответов 503; "
      f"максимальная задержка healthz {max(health_latencies):.1f} мс")
