# Auth Service

Сервис аутентификации на C++ с HTTP API и хранением пользователей в PostgreSQL. Реализует регистрацию пользователей (`POST /auth/register`) с валидацией входных данных, хешированием паролей (bcrypt) и понятными сообщениями об ошибках на русском языке.

## Стек технологий

- C++17
- Boost.Asio / Boost.Beast — асинхронный HTTP-сервер
- PostgreSQL + libpqxx — хранение данных
- nlohmann/json — работа с JSON
- spdlog — логирование
- bcrypt (через `crypt()`) — хеширование паролей
- CMake — сборка

## Требования

- Linux
- CMake >= 3.16
- Компилятор с поддержкой C++17 (GCC >= 11)
- PostgreSQL сервер (локально или в Docker)
- Библиотеки для разработки:
  - `libboost-system-dev`, `libboost-thread-dev`
  - `libpq-dev`, `libpqxx-dev`
  - `nlohmann-json3-dev`
  - `libspdlog-dev`
  - `libcrypt-dev` (для bcrypt)

Установка зависимостей на Ubuntu/Debian:

```bash
sudo apt update
sudo apt install -y build-essential cmake \
    libboost-system-dev libboost-thread-dev \
    libpq-dev libpqxx-dev \
    nlohmann-json3-dev libspdlog-dev \
    libcrypt-dev postgresql-client
```

## Установка и запуск

### 1. Настройка базы данных

Создайте базу данных и примените схему из `db/schema.sql`:

```bash
createdb -h <host> -U <user> trade_demo
psql -h <host> -U <user> -d trade_demo -f db/schema.sql
```

Схема создаёт таблицу `users` с расширением `pgcrypto` (нужно для генерации UUID через `gen_random_uuid()`).

### 2. Настройка переменных окружения

Скопируйте пример конфигурации и подставьте свои значения:

```bash
cp example.env .env
```

Содержимое `.env`:

```
DB_HOST=localhost
DB_PORT=5432
DB_NAME=trade_demo
DB_USER=postgres
DB_PASSWORD=ваш_пароль

SERVER_PORT=8080
LOG_LEVEL=info
BCRYPT_ROUNDS=12
```

Приложение само загружает `.env` при старте (переменные, уже заданные в окружении, имеют приоритет и не перезаписываются).

### 3. Сборка

```bash
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
```

### 4. Запуск

Запускать из корня проекта (там, где лежит `.env`):

```bash
./build/auth_service
```

При успешном старте в логах появится:

```
HTTP server is running: http://localhost:8080/
```

Остановка — `Ctrl+C` или `SIGTERM`, сервис завершается корректно (graceful shutdown).

## API

### POST /auth/register

Регистрация нового пользователя.

**Тело запроса (JSON):**

| Поле           | Тип     | Обязательное | Описание                                                          |
|----------------|---------|--------------|--------------------------------------------------------------------|
| `username`     | string  | да           | 1–64 символа: латинские буквы, цифры, `_`, `.`, `-`                |
| `email`        | string  | да           | корректный email, до 255 символов                                  |
| `phone`        | string  | да           | до 32 символов, формат `+`, цифры, пробелы, дефисы                  |
| `password`     | string  | да           | 8–20 символов, минимум одна заглавная, одна строчная буква и цифра  |
| `role`         | string  | нет          | `individual` (по умолчанию), `logistics_partner`, `business_account`|
| `company_name` | string  | зависит      | обязательно при `role=business_account`, до 256 символов            |
| `inn`          | string  | нет          | ИНН, 10 или 12 цифр                                                 |
| `metadata`     | object  | нет          | произвольный JSON-объект, до 4 КБ                                   |

**Пример запроса:**

```bash
curl -X POST http://localhost:8080/auth/register \
  -H "Content-Type: application/json" \
  -d '{
    "username": "ivan_petrov",
    "email": "ivan@example.com",
    "phone": "+79001234567",
    "password": "SecurePass1"
  }'
```

**Успешный ответ — `200 OK`:**

```json
{
  "success": true,
  "message": "Пользователь успешно зарегистрирован.",
  "user": {
    "id": "de510d3d-0a28-4341-82bb-18c43f446b49",
    "username": "ivan_petrov",
    "email": "ivan@example.com",
    "role": "individual"
  }
}
```

**Ответ с ошибкой:**

```json
{
  "error_code": "username_taken",
  "field": "username",
  "message": "Пользователь с таким именем уже существует"
}
```

### Коды ошибок

| HTTP статус | `error_code`             | Причина                                      |
|-------------|--------------------------|-----------------------------------------------|
| 400         | `invalid_json`           | Тело запроса не является валидным JSON        |
| 400         | `validation_error`       | Не пройдена валидация одного из полей (см. `field`) |
| 400         | `invalid_password`       | Пароль не прошёл проверку при хешировании      |
| 409         | `username_taken`         | Имя пользователя уже занято                    |
| 409         | `email_taken`            | Email уже используется                         |
| 409         | `user_already_exists`    | Конфликт уникальности на уровне БД (гонка запросов) |
| 500         | `hash_failure`           | Ошибка хеширования пароля                      |
| 500         | `database_error`         | Ошибка при обращении к базе данных             |
| 503         | `database_unavailable`   | Не удалось подключиться к базе данных          |
| 400         | `invalid_request`        | Неверный HTTP-метод или маршрут                |
| 500         | `server_error`           | Непредвиденная внутренняя ошибка               |

## Структура проекта

```
src/
  main.cpp                  — точка входа, обработка сигналов
  config/                   — загрузка и валидация конфигурации
  utils/dotenv_loader.*     — загрузка .env в окружение процесса
  server/                   — HTTP-сервер и сессии (Boost.Beast)
  handlers/register_handler.* — оркестрация регистрации
  validators/               — валидация входных данных
  security/password_hasher.* — хеширование паролей (bcrypt)
  database/user_repository.* — доступ к PostgreSQL
  errors/api_error.hpp      — типизированные ошибки API (статус + код + сообщение)
db/schema.sql               — схема таблицы users
```
