#include "user_repository.hpp"
#include "errors/api_error.hpp"
#include <spdlog/spdlog.h>
#include <stdexcept>
#include <chrono>
#include <iomanip>
#include <sstream>

User User::from_json(const nlohmann::json& json) {
    User user;
    user.username = json["username"].get<std::string>();
    user.email = json["email"].get<std::string>();
    user.phone = json["phone"].get<std::string>();
    user.role = json.value("role", "individual");
    user.is_active = true;
    
    if (json.contains("company_name") && !json["company_name"].is_null()) {
        user.company_name = json["company_name"].get<std::string>();
    }
    
    if (json.contains("inn") && !json["inn"].is_null()) {
        user.inn = json["inn"].get<std::string>();
    }
    
    if (json.contains("metadata") && !json["metadata"].is_null()) {
        user.metadata = json["metadata"];
    }
    
    return user;
}

nlohmann::json User::to_json() const {
    nlohmann::json json;
    json["id"] = id;
    json["username"] = username;
    json["email"] = email;
    json["phone"] = phone;
    json["role"] = role;
    json["is_active"] = is_active;
    json["created_at"] = created_at;
    
    if (company_name.has_value()) {
        json["company_name"] = company_name.value();
    }
    
    if (inn.has_value()) {
        json["inn"] = inn.value();
    }
    
    if (metadata.has_value()) {
        json["metadata"] = metadata.value();
    }
    
    return json;
}

UserRepository::UserRepository(const std::string& connection_string)
    : conn_(nullptr)
    , connection_string_(connection_string) {
}

UserRepository::~UserRepository() {
    disconnect();
}

bool UserRepository::connect() {
    try {
        if (conn_ && conn_->is_open()) {
            spdlog::debug("Already connected to database");
            return true;
        }
        
        spdlog::info("Connecting to PostgreSQL: {}", connection_string_);
        conn_ = std::make_unique<pqxx::connection>(connection_string_);
        
        if (!conn_->is_open()) {
            spdlog::error("Failed to connect to database");
            return false;
        }
        
        spdlog::info("Connected to PostgreSQL successfully");
        spdlog::debug("PostgreSQL version: {}", conn_->server_version());
        
        return true;
        
    } catch (const std::exception& e) {
        spdlog::error("Database connection error: {}", e.what());
        return false;
    }
}

void UserRepository::disconnect() {
    if (conn_ && conn_->is_open()) {
        try {
            conn_->close();
            spdlog::info("Disconnected from database");
        } catch (const std::exception& e) {
            spdlog::error("Error disconnecting: {}", e.what());
        }
    }
    conn_.reset();
}

bool UserRepository::username_exists(const std::string& username) {
    try {
        if (!ensure_connection()) {
            throw std::runtime_error("Cannot connect to database");
        }
        
        std::string query = "SELECT EXISTS(SELECT 1 FROM users WHERE username = $1)";
        
        pqxx::work txn(*conn_);
        pqxx::result result = txn.exec_params(query, username);
        txn.commit();
        
        if (result.empty()) {
            return false;
        }
        
        return result[0][0].as<bool>();
        
    } catch (const std::exception& e) {
        spdlog::error("Error checking username: {}", e.what());
        throw std::runtime_error("Failed to check username existence");
    }
}

bool UserRepository::email_exists(const std::string& email) {
    try {
        if (!ensure_connection()) {
            throw std::runtime_error("Cannot connect to database");
        }
        
        std::string query = "SELECT EXISTS(SELECT 1 FROM users WHERE email = $1)";
        
        pqxx::work txn(*conn_);
        pqxx::result result = txn.exec_params(query, email);
        txn.commit();
        
        if (result.empty()) {
            return false;
        }
        
        return result[0][0].as<bool>();
        
    } catch (const std::exception& e) {
        spdlog::error("Error checking email: {}", e.what());
        throw std::runtime_error("Failed to check email existence");
    }
}

std::string UserRepository::create_user(const User& user) {
    try {
        if (!ensure_connection()) {
            throw std::runtime_error("Cannot connect to database");
        }
        
        // Start transaction
        pqxx::work txn(*conn_);
        
        // Prepare query with parameters
        std::string query = R"(
            INSERT INTO users (
                username, email, phone, password, role, 
                company_name, inn, metadata, is_active
            ) VALUES ($1, $2, $3, $4, $5, $6, $7, $8, $9)
            RETURNING id, created_at
        )";
        
        std::string metadata_str = "{}";
        if (user.metadata.has_value()) {
            metadata_str = user.metadata.value().dump();
        }
        
        pqxx::result result = txn.exec_params(
            query,
            user.username,
            user.email,
            user.phone,
            user.password,
            user.role,
            user.company_name.value_or(""),
            user.inn.value_or(""),
            metadata_str,
            user.is_active
        );
        
        txn.commit();
        
        if (result.empty()) {
            throw std::runtime_error("Failed to create user: no ID returned");
        }
        
        std::string user_id = result[0][0].as<std::string>();
        std::string created_at = result[0][1].as<std::string>();
        
        spdlog::info("User created successfully: {} (ID: {})", user.username, user_id);
        
        return user_id;
        
    } catch (const pqxx::unique_violation& e) {
        spdlog::warn("Unique constraint violation: {}", e.what());
        throw ApiError(409, "user_already_exists", "Пользователь с таким именем или email уже существует");
    } catch (const pqxx::sql_error& e) {
        spdlog::error("SQL error: {}", e.what());
        spdlog::error("Query: {}", e.query());
        throw ApiError(500, "database_error", "Ошибка базы данных при создании пользователя");
    } catch (const std::exception& e) {
        spdlog::error("Error creating user: {}", e.what());
        throw ApiError(500, "database_error", "Не удалось создать пользователя");
    }
}

std::optional<User> UserRepository::get_user_by_id(const std::string& id) {
    try {
        if (!ensure_connection()) {
            throw std::runtime_error("Cannot connect to database");
        }
        
        std::string query = R"(
            SELECT id, username, email, phone, password, role, 
                   company_name, inn, metadata, is_active, created_at 
            FROM users 
            WHERE id = $1 AND is_active = true
        )";
        
        pqxx::work txn(*conn_);
        pqxx::result result = txn.exec_params(query, id);
        txn.commit();
        
        if (result.empty()) {
            return std::nullopt;
        }
        
        return parse_user(result[0]);
        
    } catch (const std::exception& e) {
        spdlog::error("Error getting user by ID: {}", e.what());
        return std::nullopt;
    }
}

std::optional<User> UserRepository::get_user_by_username(const std::string& username) {
    try {
        if (!ensure_connection()) {
            throw std::runtime_error("Cannot connect to database");
        }
        
        std::string query = R"(
            SELECT id, username, email, phone, password, role, 
                   company_name, inn, metadata, is_active, created_at 
            FROM users 
            WHERE username = $1 AND is_active = true
        )";
        
        pqxx::work txn(*conn_);
        pqxx::result result = txn.exec_params(query, username);
        txn.commit();
        
        if (result.empty()) {
            return std::nullopt;
        }
        
        return parse_user(result[0]);
        
    } catch (const std::exception& e) {
        spdlog::error("Error getting user by username: {}", e.what());
        return std::nullopt;
    }
}

std::optional<User> UserRepository::get_user_by_email(const std::string& email) {
    try {
        if (!ensure_connection()) {
            throw std::runtime_error("Cannot connect to database");
        }
        
        std::string query = R"(
            SELECT id, username, email, phone, password, role, 
                   company_name, inn, metadata, is_active, created_at 
            FROM users 
            WHERE email = $1 AND is_active = true
        )";
        
        pqxx::work txn(*conn_);
        pqxx::result result = txn.exec_params(query, email);
        txn.commit();
        
        if (result.empty()) {
            return std::nullopt;
        }
        
        return parse_user(result[0]);
        
    } catch (const std::exception& e) {
        spdlog::error("Error getting user by email: {}", e.what());
        return std::nullopt;
    }
}

bool UserRepository::update_user(const User& user) {
    try {
        if (!ensure_connection()) {
            throw std::runtime_error("Cannot connect to database");
        }
        
        std::string query = R"(
            UPDATE users SET
                username = $1,
                email = $2,
                phone = $3,
                role = $4,
                company_name = $5,
                inn = $6,
                metadata = $7,
                is_active = $8
            WHERE id = $9
        )";
        
        // Prepare metadata as JSON string
        std::string metadata_str = "{}";
        if (user.metadata.has_value()) {
            metadata_str = user.metadata.value().dump();
        }
        
        pqxx::work txn(*conn_);
        pqxx::result result = txn.exec_params(
            query,
            user.username,
            user.email,
            user.phone,
            user.role,
            user.company_name.value_or(""),
            user.inn.value_or(""),
            metadata_str,
            user.is_active,
            user.id
        );
        
        txn.commit();
        
        bool updated = result.affected_rows() > 0;
        if (updated) {
            spdlog::debug("User updated: {}", user.username);
        } else {
            spdlog::warn("User not found for update: {}", user.id);
        }
        
        return updated;
        
    } catch (const std::exception& e) {
        spdlog::error("Error updating user: {}", e.what());
        return false;
    }
}

bool UserRepository::delete_user(const std::string& id) {
    try {
        if (!ensure_connection()) {
            throw std::runtime_error("Cannot connect to database");
        }
        
        // Soft delete - set is_active to false
        std::string query = "UPDATE users SET is_active = false WHERE id = $1";
        
        pqxx::work txn(*conn_);
        pqxx::result result = txn.exec_params(query, id);
        txn.commit();
        
        bool deleted = result.affected_rows() > 0;
        if (deleted) {
            spdlog::info("User soft deleted: {}", id);
        } else {
            spdlog::warn("User not found for deletion: {}", id);
        }
        
        return deleted;
        
    } catch (const std::exception& e) {
        spdlog::error("Error deleting user: {}", e.what());
        return false;
    }
}

bool UserRepository::hard_delete_user(const std::string& id) {
    try {
        if (!ensure_connection()) {
            throw std::runtime_error("Cannot connect to database");
        }
        
        // Hard delete - permanently remove from database
        std::string query = "DELETE FROM users WHERE id = $1";
        
        pqxx::work txn(*conn_);
        pqxx::result result = txn.exec_params(query, id);
        txn.commit();
        
        bool deleted = result.affected_rows() > 0;
        if (deleted) {
            spdlog::warn("User hard deleted: {}", id);
        } else {
            spdlog::warn("User not found for hard deletion: {}", id);
        }
        
        return deleted;
        
    } catch (const std::exception& e) {
        spdlog::error("Error hard deleting user: {}", e.what());
        return false;
    }
}

bool UserRepository::count_users(size_t& count) {
    try {
        if (!ensure_connection()) {
            throw std::runtime_error("Cannot connect to database");
        }
        
        std::string query = "SELECT COUNT(*) FROM users WHERE is_active = true";
        
        pqxx::work txn(*conn_);
        pqxx::result result = txn.exec(query);
        txn.commit();
        
        if (result.empty()) {
            count = 0;
            return false;
        }
        
        count = result[0][0].as<size_t>();
        return true;
        
    } catch (const std::exception& e) {
        spdlog::error("Error counting users: {}", e.what());
        return false;
    }
}

std::vector<User> UserRepository::get_all_users(size_t limit, size_t offset) {
    std::vector<User> users;
    
    try {
        if (!ensure_connection()) {
            throw std::runtime_error("Cannot connect to database");
        }
        
        std::string query = R"(
            SELECT id, username, email, phone, password, role, 
                   company_name, inn, metadata, is_active, created_at 
            FROM users 
            WHERE is_active = true
            ORDER BY created_at DESC
            LIMIT $1 OFFSET $2
        )";
        
        pqxx::work txn(*conn_);
        pqxx::result result = txn.exec_params(query, limit, offset);
        txn.commit();
        
        for (const auto& row : result) {
            users.push_back(parse_user(row));
        }
        
        spdlog::debug("Retrieved {} users", users.size());
        
    } catch (const std::exception& e) {
        spdlog::error("Error getting all users: {}", e.what());
    }
    
    return users;
}

bool UserRepository::update_password(const std::string& user_id, const std::string& new_password_hash) {
    try {
        if (!ensure_connection()) {
            throw std::runtime_error("Cannot connect to database");
        }
        
        std::string query = "UPDATE users SET password = $1 WHERE id = $2";
        
        pqxx::work txn(*conn_);
        pqxx::result result = txn.exec_params(query, new_password_hash, user_id);
        txn.commit();
        
        bool updated = result.affected_rows() > 0;
        if (updated) {
            spdlog::info("Password updated for user: {}", user_id);
        } else {
            spdlog::warn("User not found for password update: {}", user_id);
        }
        
        return updated;
        
    } catch (const std::exception& e) {
        spdlog::error("Error updating password: {}", e.what());
        return false;
    }
}

bool UserRepository::activate_user(const std::string& user_id) {
    try {
        if (!ensure_connection()) {
            throw std::runtime_error("Cannot connect to database");
        }
        
        std::string query = "UPDATE users SET is_active = true WHERE id = $1";
        
        pqxx::work txn(*conn_);
        pqxx::result result = txn.exec_params(query, user_id);
        txn.commit();
        
        bool activated = result.affected_rows() > 0;
        if (activated) {
            spdlog::info("User activated: {}", user_id);
        }
        
        return activated;
        
    } catch (const std::exception& e) {
        spdlog::error("Error activating user: {}", e.what());
        return false;
    }
}

bool UserRepository::deactivate_user(const std::string& user_id) {
    try {
        if (!ensure_connection()) {
            throw std::runtime_error("Cannot connect to database");
        }
        
        std::string query = "UPDATE users SET is_active = false WHERE id = $1";
        
        pqxx::work txn(*conn_);
        pqxx::result result = txn.exec_params(query, user_id);
        txn.commit();
        
        bool deactivated = result.affected_rows() > 0;
        if (deactivated) {
            spdlog::info("User deactivated: {}", user_id);
        }
        
        return deactivated;
        
    } catch (const std::exception& e) {
        spdlog::error("Error deactivating user: {}", e.what());
        return false;
    }
}

bool UserRepository::ensure_connection() {
    if (!is_connected()) {
        return connect();
    }
    return true;
}

User UserRepository::parse_user(const pqxx::row& row) {
    User user;
    user.id = row["id"].as<std::string>();
    user.username = row["username"].as<std::string>();
    user.email = row["email"].as<std::string>();
    user.phone = row["phone"].as<std::string>();
    user.password = row["password"].as<std::string>();
    user.role = row["role"].as<std::string>();
    user.is_active = row["is_active"].as<bool>();
    user.created_at = row["created_at"].as<std::string>();
    
    // Optional fields
    if (!row["company_name"].is_null()) {
        user.company_name = row["company_name"].as<std::string>();
    }
    
    if (!row["inn"].is_null()) {
        user.inn = row["inn"].as<std::string>();
    }
    
    if (!row["metadata"].is_null()) {
        try {
            std::string metadata_str = row["metadata"].as<std::string>();
            if (!metadata_str.empty()) {
                user.metadata = nlohmann::json::parse(metadata_str);
            }
        } catch (const std::exception& e) {
            spdlog::warn("Failed to parse metadata for user {}: {}", user.id, e.what());
        }
    }
    
    return user;
}

template<typename... Args>
pqxx::result UserRepository::execute_params(const std::string& query, Args&&... args) {
    if (!is_connected()) {
        throw std::runtime_error("Database not connected");
    }
    
    pqxx::work txn(*conn_);
    pqxx::result result = txn.exec_params(query, std::forward<Args>(args)...);
    txn.commit();
    return result;
}

pqxx::result UserRepository::execute(const std::string& query) {
    if (!is_connected()) {
        throw std::runtime_error("Database not connected");
    }
    
    pqxx::work txn(*conn_);
    pqxx::result result = txn.exec(query);
    txn.commit();
    return result;
}