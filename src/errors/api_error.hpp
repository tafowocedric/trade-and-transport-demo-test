#pragma once

#include <stdexcept>
#include <string>

class ApiError : public std::runtime_error {
public:
    ApiError(int http_status, std::string error_code, const std::string& message, std::string field = "")
        : std::runtime_error(message)
        , http_status_(http_status)
        , error_code_(std::move(error_code))
        , field_(std::move(field)) {}

    int http_status() const { return http_status_; }
    const std::string& error_code() const { return error_code_; }
    const std::string& field() const { return field_; }

private:
    int http_status_;
    std::string error_code_;
    std::string field_;
};
