cmake_minimum_required(VERSION 3.16)
project(AuthService)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Find dependencies
find_package(Boost REQUIRED COMPONENTS system thread)
find_package(PostgreSQL REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(spdlog REQUIRED)
find_package(Threads REQUIRED)

# Find crypt for bcrypt
find_library(CRYPT_LIB crypt REQUIRED)
find_library(PQXX_LIB pqxx REQUIRED)

# Collect all source files
set(SOURCES
    src/main.cpp
    src/utils/dotenv_loader.cpp
    src/config/config.cpp
    src/security/password_hasher.cpp
    src/validators/validator.cpp
    src/database/user_repository.cpp
    src/handlers/register_handler.cpp
    src/server/http_server.cpp
    src/server/http_session.cpp
)

# Add executable
add_executable(auth_service ${SOURCES})

# Link libraries
target_link_libraries(auth_service
    Boost::system
    Boost::thread
    PostgreSQL::PostgreSQL
    nlohmann_json::nlohmann_json
    spdlog::spdlog
    ${CRYPT_LIB}
    ${PQXX_LIB}
    Threads::Threads
)

# Include directories
target_include_directories(auth_service PRIVATE src)

# Set compile options
target_compile_options(auth_service PRIVATE -Wall -Wextra -O2 -DNDEBUG)
