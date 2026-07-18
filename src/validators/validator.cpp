#include "validator.hpp"
#include <spdlog/spdlog.h>
#include <algorithm>

const std::vector<std::string> Validator::ALLOWED_ROLES = {
    "individual",
    "logistics_partner",
    "business_account"
};

ValidationResult Validator::validate(const nlohmann::json& request) {
    // Check if request is an object
    if (!request.is_object()) {
        return {false, {}, "validation_error", "Тело запроса должно быть JSON-объектом"};
    }

    // Check required fields
    const std::vector<std::string> required_fields = {"username", "email", "phone", "password"};
    for (const auto& field : required_fields) {
        if (!request.contains(field) || request[field].is_null()) {
            return {false, field, "validation_error", "Поле '" + field + "' обязательно для заполнения"};
        }
    }

    auto username_result = validate_username(request["username"]);
    if (!username_result.is_valid) return username_result;

    auto email_result = validate_email(request["email"]);
    if (!email_result.is_valid) return email_result;

    auto phone_result = validate_phone(request["phone"]);
    if (!phone_result.is_valid) return phone_result;

    auto password_result = validate_password(request["password"]);
    if (!password_result.is_valid) return password_result;

    std::string role = ALLOWED_ROLES[0]; // Default role
    if (request.contains("role") && !request["role"].is_null()) {
        role = request["role"];
        auto role_result = validate_role(role);
        if (!role_result.is_valid) return role_result;
    }

    if (role == "business_account") {
        if (!request.contains("company_name") || request["company_name"].is_null()) {
            return {false, "company_name", "validation_error", "Поле 'company_name' обязательно для роли business_account"};
        }
        auto company_name_result = validate_company_name(request["company_name"], role);
        if (!company_name_result.is_valid) return company_name_result;
    }

    if (request.contains("inn") && !request["inn"].is_null()) {
        auto inn_result = validate_inn(request["inn"]);
        if (!inn_result.is_valid) return inn_result;
    }

    if (request.contains("metadata") && !request["metadata"].is_null()) {
        auto metadata_result = validate_metadata(request["metadata"]);
        if (!metadata_result.is_valid) return metadata_result;
    }

    return {true, {}, {}, {}};
}

ValidationResult Validator::validate_username(const std::string& username) {
    if (username.length() < 1 || username.length() > 64) {
        return {false, "username", "validation_error",
                "Имя пользователя должно содержать от 1 до 64 символов"};
    }

    // Check allowed characters: alphanumeric, underscore, dot
    std::regex username_regex("^[a-zA-Z0-9_.-]+$");
    if (!std::regex_match(username, username_regex)) {
        return {false, "username", "validation_error", "Имя пользователя может содержать только латинские буквы, цифры, символ подчёркивания, точку и дефис"};
    }
    
    return {true, {}, {}, {}};
}

ValidationResult Validator::validate_email(const std::string& email) {
    if (email.length() > 255) {
        return {false, "email", "validation_error", "Email не должен превышать 255 символов"};
    }

    if (!is_valid_email(email)) {
        return {false, "email", "validation_error", "Неверный формат email"};
    }

    return {true, {}, {}, {}};
}

ValidationResult Validator::validate_phone(const std::string& phone) {
    if (phone.empty()) {
        return {false, "phone", "validation_error", "Номер телефона обязателен"};
    }

    if (phone.length() > 32) {
        return {false, "phone", "validation_error", "Номер телефона не должен превышать 32 символа"};
    }

    if (!is_valid_phone(phone)) {
        return {false, "phone", "validation_error", "Неверный формат номера телефона"};
    }

    return {true, {}, {}, {}};
}

ValidationResult Validator::validate_password(const std::string& password) {
    if (password.length() < 8 || password.length() > 20) {
        return {false, "password", "validation_error", "Пароль должен содержать от 8 до 20 символов"};
    }

    if (!std::regex_search(password, std::regex("[A-Z]"))) {
        return {false, "password", "validation_error", "Пароль должен содержать хотя бы одну заглавную букву"};
    }

    // Check for at least one lowercase letter
    if (!std::regex_search(password, std::regex("[a-z]"))) {
        return {false, "password", "validation_error", "Пароль должен содержать хотя бы одну строчную букву"};
    }

    // Check for at least one digit
    if (!std::regex_search(password, std::regex("[0-9]"))) {
        return {false, "password", "validation_error", "Пароль должен содержать хотя бы одну цифру"};
    }
    
    return {true, {}, {}, {}};
}

ValidationResult Validator::validate_role(const std::string& role) {
    auto it = std::find(ALLOWED_ROLES.begin(), ALLOWED_ROLES.end(), role);
    
    if (it == ALLOWED_ROLES.end()) {
        std::string error_msg = "Роль '" + role + "' недопустима. ";
        error_msg += "Доступные роли: ";

        for (size_t i = 0; i < ALLOWED_ROLES.size(); ++i) {
            if (i > 0) error_msg += (i == ALLOWED_ROLES.size() - 1) ? " или " : ", ";
            error_msg += "'" + ALLOWED_ROLES[i] + "'";
        }
        
        return {false, "role", "validation_error", error_msg};
    }
    
    return {true, {}, {}, {}};
}

ValidationResult Validator::validate_company_name(const std::string& company_name, const std::string& role) {
    if (role == "business_account") {
        if (company_name.empty()) {
            return {false, "company_name", "validation_error", "Название компании обязательно для роли business_account"};
        }
        if (company_name.length() > 256) {
            return {false, "company_name", "validation_error", "Название компании не должно превышать 256 символов"};
        }
    }
    
    return {true, {}, {}, {}};
}

ValidationResult Validator::validate_inn(const std::string& inn) {
    if (inn.empty()) {
        return {true, {}, {}, {}}; // INN is optional
    }
    
    if (!std::regex_match(inn, std::regex("^[0-9]+$"))) {
        return {false, "inn", "validation_error", "ИНН должен содержать только цифры"};
    }

    // Check length: 10 or 12 digits
    if (inn.length() != 10 && inn.length() != 12) {
        return {false, "inn", "validation_error", "ИНН должен содержать 10 или 12 цифр"};
    }
    
    // Optional: INN checksum validation for Russian INN
    if (!is_valid_inn(inn)) {
        spdlog::debug("INN checksum validation warning: {}", inn);
    }
    
    return {true, {}, {}, {}};
}

ValidationResult Validator::validate_metadata(const nlohmann::json& metadata) {
    if (!metadata.is_object()) {
        return {false, "metadata", "validation_error", "Metadata должен быть JSON-объектом"};
    }

    // Check size (max 4KB)
    size_t size = get_json_size(metadata);
    if (size > MAX_METADATA_SIZE) {
        return {false, "metadata", "validation_error", "Размер metadata превышает лимит в 4KB"};
    }
    
    return {true, {}, {}, {}};
}

bool Validator::is_valid_email(const std::string& email) {
    // Simple regex for email validation
    const std::regex email_regex(R"(^[a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,}$)");
    return std::regex_match(email, email_regex);
}

bool Validator::is_valid_phone(const std::string& phone) {
    // Simple regex for phone validation (allows +, digits, spaces, dashes)
    const std::regex phone_regex(R"(^\+?[0-9\s\-]+$)");
    return std::regex_match(phone, phone_regex);
}

bool Validator::is_valid_inn(const std::string& inn) { // Simple INN validation (Russian)
    if (inn.length() == 10) { // 10-digit INN checksum
        const int weights[10] = {2, 4, 10, 3, 5, 9, 4, 6, 8, 0};
        int sum = 0;
        for (size_t i = 0; i < 9; ++i) {
            sum += (inn[i] - '0') * weights[i];
        }
        int checksum = sum % 11;
        if (checksum > 9) checksum %= 10;
        return checksum == (inn[9] - '0');
    } else if (inn.length() == 12) { // 12-digit INN checksum
        const int weights_1[12] = {7, 2, 4, 10, 3, 5, 9, 4, 6, 8, 0, 0};
        const int weights_2[12] = {3, 7, 2, 4, 10, 3, 5, 9, 4, 6, 8, 0};
        
        int sum1 = 0, sum2 = 0;
        for (size_t i = 0; i < 10; ++i) {
            sum1 += (inn[i] - '0') * weights_1[i];
            sum2 += (inn[i] - '0') * weights_2[i];
        }
        
        int checksum1 = sum1 % 11;
        if (checksum1 > 9) checksum1 %= 10;
        
        int checksum2 = sum2 % 11;
        if (checksum2 > 9) checksum2 %= 10;
        
        return (checksum1 == (inn[10] - '0')) && (checksum2 == (inn[11] - '0'));
    }
    
    return false;
}

bool Validator::is_valid_json_object(const nlohmann::json& data) {
    return data.is_object();
}

size_t Validator::get_json_size(const nlohmann::json& data) {
    std::string serialized = data.dump();
    return serialized.size();
}
