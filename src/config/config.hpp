#pragma once

#include <string>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

struct Config {
    // Database configuration
    std::string db_host;
    int db_port;
    std::string db_name;
    std::string db_user;
    std::string db_password;
    
    // Server configuration
    int server_port;
    
    // Logging configuration (optional)
    std::string log_level;
    
    // Password hashing configuration
    int bcrypt_rounds;
    
    // Load configuration from environment variables
    static Config from_env();
    
    // Validate configuration
    void validate() const;
    
    // Print configuration (for debugging, hides sensitive data)
    void print() const;
};