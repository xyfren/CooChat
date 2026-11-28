# CooChat

## Сборка проекта

Нужен Docker с Compose. 
Из корня проекта с файлом .env запусти контейнеры.

```bash
docker compose up -d --build
```

При `SERVER_PORT=8080` проверка доступна на [127.0.0.1:8080/healthz](http://127.0.0.1:8080/healthz).
