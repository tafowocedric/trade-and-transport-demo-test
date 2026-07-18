#pragma once

#include <string>
#include <memory>
#include <optional>
#include <vector>
#include <nlohmann/json.hpp>
#include <pqxx/pqxx>

struct User {
    std::string id;
    std::string username;
    std::string email;
    std::string phone;
    std::string password;
    std::string role;
    std::optional<std::string> company_name;
    std::optional<std::string> inn;
    std::optional<nlohmann::json> metadata;
    bool is_active;
    std::string created_at;
    
    static User from_json(const nlohmann::json& json);
    nlohmann::json to_json() const;
};

class UserRepository {
public:
    explicit UserRepository(const std::string& connection_string);
    ~UserRepository();
    
    // Connection
    bool connect();
    void disconnect();
    bool is_connected() const { return conn_ != nullptr && conn_->is_open(); }
    
    // User checks
    bool username_exists(const std::string& username);
    bool email_exists(const std::string& email);
    
    // CRUD operations
    std::string create_user(const User& user);
    std::optional<User> get_user_by_id(const std::string& id);
    std::optional<User> get_user_by_username(const std::string& username);
    std::optional<User> get_user_by_email(const std::string& email);
    bool update_user(const User& user);
    bool delete_user(const std::string& id);      // Soft delete
    bool hard_delete_user(const std::string& id); // Permanent delete
    
    // Additional operations
    bool count_users(size_t& count);
    std::vector<User> get_all_users(size_t limit = 100, size_t offset = 0);
    bool update_password(const std::string& user_id, const std::string& new_password_hash);
    bool activate_user(const std::string& user_id);
    bool deactivate_user(const std::string& user_id);
    
private:
    std::unique_ptr<pqxx::connection> conn_;
    std::string connection_string_;
    
    bool ensure_connection();
    User parse_user(const pqxx::row& row);
    
    template<typename... Args>
    pqxx::result execute_params(const std::string& query, Args&&... args);
    
    pqxx::result execute(const std::string& query);
};