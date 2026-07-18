#include <spdlog/spdlog.h>
#include <random>
#include <crypt.h>
#include "password_hasher.hpp"

PasswordHasher::PasswordHasher(int rounds): rounds_(rounds) {
    if (rounds_ < 4 || rounds_ > 31) {
        spdlog::warn("Invalid bcrypt rounds {}, using default 12", rounds_);
        rounds_ = 12;
    }
}

std::string PasswordHasher::generate_salt() {
    const char* salt_chars = "./0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    const size_t salt_length = 22;

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 61);

    std::string salt = "$2b$" + std::to_string(rounds_) + "$";
    for (size_t i = 0; i < salt_length; ++i) {
        salt += salt_chars[dis(gen)];
    }
    return salt;
}

std::string PasswordHasher::hash(const std::string& password) {
    if (password.empty()) {
        throw std::invalid_argument("Пароль не может быть пустым");
    }

    if (password.length() < 8) {
        throw std::invalid_argument("Пароль должен содержать минимум 8 символов");
    }

    try {
        const std::string salt = generate_salt();
        char* hashed = crypt(password.c_str(), salt.c_str());
        if (!hashed) {
            throw std::runtime_error("Failed to hash password");
        }
        
        std::string hash_result(hashed);

        if (!is_valid_bcrypt_hash(hash_result)) {
            throw std::runtime_error("Generated hash is not a valid bcrypt hash");
        }

        return hash_result;
    }
    catch(const std::exception& e) {
        spdlog::error("Password hashing failed: {}", e.what());
        throw std::runtime_error("Failed to hash password");
    }
    
}

bool PasswordHasher::verify(const std::string& password, const std::string& hash) {
    if (password.empty()) {
        spdlog::debug("Empty password provided for verification");
        return false;
    }
    
    if (hash.empty()) {
        spdlog::debug("Empty hash provided for verification");
        return false;
    }
    
    if (!is_valid_bcrypt_hash(hash)) {
        spdlog::warn("Invalid bcrypt hash format during verification");
        return false;
    }
    
    try {
        char* result = crypt(password.c_str(), hash.c_str());
        if (!result) {
            spdlog::error("crypt() failed during verification");
            return false;
        }
        return true;
    }
    catch(const std::exception& e) {
        spdlog::error("Password verification failed: {}", e.what());
        return false;
    }
}

bool PasswordHasher::is_valid_bcrypt_hash(const std::string& hash) {
    if (hash.length() < 29) {
        return false;
    }

    if (hash.substr(0, 3) != "$2b$" && hash.substr(0, 4) != "$2b$" && hash.substr(0, 3) != "$2a$" && hash.substr(0, 3) != "$2y$") {
        return false;
    }

    size_t dollar_pos = hash.find('$', 4);
    if (dollar_pos == std::string::npos || dollar_pos < 6) {
        return false;
    }

    std::string rounds_str = hash.substr(4, dollar_pos - 4);
    try {
        int rounds = std::stoi(rounds_str);
        if (rounds < 4 || rounds > 31) {
            return false;
        }
    } catch (const std::exception&) {
        return false;
    }
    
    return true;
}


