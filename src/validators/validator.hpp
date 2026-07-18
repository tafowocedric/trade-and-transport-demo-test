#pragma once

#include <string>
#include <nlohmann/json.hpp>
#include <regex>
#include <optional>

struct ValidationResult {
    bool is_valid;
    std::optional<std::string> field;
    std::optional<std::string> error_code;
    std::optional<std::string> error_message;
};

class Validator {
public:
    Validator() = default;

    ValidationResult validate(const nlohmann::json& request);

    ValidationResult validate_username(const std::string& username);
    ValidationResult validate_email(const std::string& email);
    ValidationResult validate_phone(const std::string& phone);
    ValidationResult validate_password(const std::string& password);
    ValidationResult validate_role(const std::string& role);
    ValidationResult validate_company_name(const std::string& company_name, const std::string& role);
    ValidationResult validate_inn(const std::string& inn);
    ValidationResult validate_metadata(const nlohmann::json& metadata);

private:
    bool is_valid_email(const std::string& email);
    bool is_valid_phone(const std::string& phone);
    bool is_valid_inn(const std::string& inn);
    bool is_valid_json_object(const nlohmann::json& data);
    size_t get_json_size(const nlohmann::json& data);

    static constexpr size_t MAX_METADATA_SIZE = 4096; // 4KB
    static const std::vector<std::string> ALLOWED_ROLES;
};