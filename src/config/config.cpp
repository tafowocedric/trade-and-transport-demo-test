#include "config.hpp"
#include <spdlog/spdlog.h>

Config Config::from_env() {
    Config config;
    
    // Load database configuration from environment variables
    const char* db_host = std::getenv("DB_HOST");
    const char* db_port = std::getenv("DB_PORT");
    const char* db_name = std::getenv("DB_NAME");
    const char* db_user = std::getenv("DB_USER");
    const char* db_password = std::getenv("DB_PASSWORD");
    
    if (!db_host || !db_port || !db_name || !db_user || !db_password) {
        throw std::runtime_error("Missing required database environment variables.");
    }
    
    config.db_host = db_host;
    config.db_port = std::stoi(db_port);
    config.db_name = db_name;
    config.db_user = db_user;
    config.db_password = db_password;
    
    // Load server configuration from environment variables
    const char* server_port = std::getenv("SERVER_PORT");
    if (!server_port) {
        throw std::runtime_error("Missing required server port environment variable.");
    }
    
    config.server_port = std::stoi(server_port);
    
    // Load logging configuration (optional)
    const char* log_level = std::getenv("LOG_LEVEL");
    config.log_level = log_level ? log_level : "info"; // Default to "info" if not set
    
    // Load password hashing configuration
    const char* bcrypt_rounds = std::getenv("BCRYPT_ROUNDS");
    if (!bcrypt_rounds) {
        throw std::runtime_error("Missing required bcrypt rounds environment variable.");
    }
    
    config.bcrypt_rounds = std::stoi(bcrypt_rounds);
    
    return config;
}

void Config::validate() const {
    if (db_host.empty()) {
        throw std::runtime_error("DB_HOST cannot be empty");
    }
    
    if (db_port <= 0 || db_port > 65535) {
        throw std::runtime_error("DB_PORT must be between 1 and 65535");
    }
    
    if (db_name.empty()) {
        throw std::runtime_error("DB_NAME cannot be empty");
    }
    
    if (db_user.empty()) {
        throw std::runtime_error("DB_USER cannot be empty");
    }
    
    if (db_password.empty()) {
        spdlog::warn("DB_PASSWORD is empty - this might cause connection issues");
    }
    
    if (server_port <= 0 || server_port > 65535) {
        throw std::runtime_error("SERVER_PORT must be between 1 and 65535");
    }
    
    if (bcrypt_rounds < 4 || bcrypt_rounds > 31) {
        throw std::runtime_error("BCRYPT_ROUNDS must be between 4 and 31");
    }
}

void Config::print() const {
    spdlog::info("=== Configuration ===");
    spdlog::info("  DB_HOST: {}", db_host);
    spdlog::info("  DB_PORT: {}", db_port);
    spdlog::info("  DB_NAME: {}", db_name);
    spdlog::info("  DB_USER: {}", db_user);
    spdlog::info("  DB_PASSWORD: [HIDDEN]");
    spdlog::info("  SERVER_PORT: {}", server_port);
    spdlog::info("  LOG_LEVEL: {}", log_level);
    spdlog::info("  BCRYPT_ROUNDS: {}", bcrypt_rounds);
    spdlog::info("=====================");
}

std::string get_postgres_connection_string(const Config& config) {
    std::string connection_string = "host=" + config.db_host + " port=" + std::to_string(config.db_port) + 
        " dbname=" + config.db_name + " user=" + config.db_user + " password=" + config.db_password;
    
    if (!config.log_level.empty()) {
        connection_string += " log_level=" + config.log_level;
    }
    
    return connection_string;
}