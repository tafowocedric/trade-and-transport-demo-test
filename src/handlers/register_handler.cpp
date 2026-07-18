#include "register_handler.hpp"
#include "validators/validator.hpp"
#include "security/password_hasher.hpp"
#include "database/user_repository.hpp"
#include "utils/logger.hpp"
#include "config/config.hpp"
#include "errors/api_error.hpp"
#include <spdlog/spdlog.h>
#include <stdexcept>

std::string RegisterHandler::handle(const std::string& request_body) {
    try {
        auto request = parse_request(request_body);
        validate_request(request);
        
        std::string password_hash = hash_password(request["password"]);
        std::string user_id = save_user(request, password_hash);
        
        auto response = build_response(user_id, request);
        return response.dump();
        
    } catch (const std::exception& e) {
        spdlog::error("Registration failed: {}", e.what());
        throw;
    }
}

nlohmann::json RegisterHandler::parse_request(const std::string& body) {
    try {
        return nlohmann::json::parse(body);
    } catch (const nlohmann::json::exception& e) {
        throw ApiError(400, "invalid_json", "Неверный формат JSON");
    }
}

void RegisterHandler::validate_request(const nlohmann::json& data) {
    Validator validator;
    auto result = validator.validate(data);

    if (!result.is_valid) {
        std::string error_msg = result.error_message.has_value() ? result.error_message.value() : "Ошибка валидации";
        std::string error_code = result.error_code.value_or("validation_error");
        std::string field = result.field.value_or("");
        throw ApiError(400, error_code, error_msg, field);
    }
}

std::string RegisterHandler::hash_password(const std::string& password) {
    try {
        PasswordHasher hasher;
        return hasher.hash(password);
    } catch (const std::invalid_argument& e) {
        throw ApiError(400, "invalid_password", e.what());
    } catch (const std::exception& e) {
        throw ApiError(500, "hash_failure", "Не удалось хешировать пароль");
    }
}

std::string RegisterHandler::save_user(const nlohmann::json& user_data, const std::string& password_hash) {
    try {
        Config config = Config::from_env();
        std::string conn_str = "host=" + config.db_host + " port=" + std::to_string(config.db_port) +
            " dbname=" + config.db_name + " user=" + config.db_user + " password=" + config.db_password;

        UserRepository repo(conn_str);
        if (!repo.connect()) {
            throw ApiError(503, "database_unavailable", "Не удалось подключиться к базе данных");
        }

        std::string username = user_data["username"];
        std::string email = user_data["email"];

        if (repo.username_exists(username)) {
            throw ApiError(409, "username_taken", "Пользователь с таким именем уже существует", "username");
        }

        if (repo.email_exists(email)) {
            throw ApiError(409, "email_taken", "Пользователь с таким email уже существует", "email");
        }

        User user = User::from_json(user_data);
        user.password = password_hash;

        std::string user_id = repo.create_user(user);

        spdlog::info("User saved successfully: {}", username);
        return user_id;

    } catch (const ApiError& e) {
        spdlog::error("Failed to save user: {}", e.what());
        throw;
    } catch (const std::exception& e) {
        spdlog::error("Failed to save user: {}", e.what());
        throw ApiError(500, "database_error", "Не удалось сохранить пользователя в базе данных");
    }
}

nlohmann::json RegisterHandler::build_response(const std::string& user_id, const nlohmann::json& user_data) {
    nlohmann::json response;
    response["success"] = true;
    response["message"] = "Пользователь успешно зарегистрирован.";
    
    nlohmann::json user;
    user["id"] = user_id;
    user["username"] = user_data["username"];
    user["email"] = user_data["email"];
    user["role"] = user_data.value("role", "individual");
    
    response["user"] = user;
    
    return response;
}