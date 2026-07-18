#pragma once

#include <string>
#include <nlohmann/json.hpp>

class RegisterHandler {
public:
    RegisterHandler() = default;

    std::string handle(const std::string& body);

private:
    nlohmann::json parse_request(const std::string& body);
    void validate_request(const nlohmann::json& request_json);
    std::string hash_password(const std::string& password);
    std::string save_user(const nlohmann::json& user_data, const std::string& password_hash);
    nlohmann::json build_response(const std::string& user_id, const nlohmann::json& user_data);
};