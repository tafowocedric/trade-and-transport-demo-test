#pragma once

#include <string>

namespace dotenv {
    void load(const std::string& path = ".env");
}
