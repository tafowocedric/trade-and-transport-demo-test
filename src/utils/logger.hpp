#pragma once

#include <memory>
#include <vector>
#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <iostream>

class Logger {
public:
    static void init() {
        try {
            auto console_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
            auto file_sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>("logs/auth_service.log", true);
            
            std::vector<spdlog::sink_ptr> sinks = {console_sink, file_sink};
            
            // Create logger with multiple sinks
            auto logger = std::make_shared<spdlog::logger>("auth_service", sinks.begin(), sinks.end());
            
            spdlog::set_default_logger(logger);
            
            // Set pattern: timestamp | log level | message
            spdlog::set_pattern("[%Y-%m-%d %H:%M:%S] [%^%l%$] [%s:%#] %v");
            
            // Set log level (can be read from config)
            spdlog::set_level(spdlog::level::debug);
            
            // Flush immediately for info and above
            spdlog::flush_on(spdlog::level::info);
            spdlog::info("Logger initialized successfully");
            
        } catch (const spdlog::spdlog_ex& ex) {
            std::cerr << "Logger initialization failed: " << ex.what() << std::endl;
        }
    }
    
    // Convenience methods (optional)
    static void info(const std::string& msg) {
        spdlog::info(msg);
    }
    
    static void debug(const std::string& msg) {
        spdlog::debug(msg);
    }
    
    static void warn(const std::string& msg) {
        spdlog::warn(msg);
    }
    
    static void error(const std::string& msg) {
        spdlog::error(msg);
    }
    
    static void critical(const std::string& msg) {
        spdlog::critical(msg);
    }
    
    // Set log level from string
    static void set_level(const std::string& level) {
        if (level == "debug") spdlog::set_level(spdlog::level::debug);
        else if (level == "info") spdlog::set_level(spdlog::level::info);
        else if (level == "warn") spdlog::set_level(spdlog::level::warn);
        else if (level == "error") spdlog::set_level(spdlog::level::err);
        else if (level == "critical") spdlog::set_level(spdlog::level::critical);
        else spdlog::set_level(spdlog::level::info);
    }
};

// Convenience macros for logging with file and line numbers
#define LOG_INFO(...) spdlog::info(__VA_ARGS__)
#define LOG_DEBUG(...) spdlog::debug(__VA_ARGS__)
#define LOG_WARN(...) spdlog::warn(__VA_ARGS__)
#define LOG_ERROR(...) spdlog::error(__VA_ARGS__)
#define LOG_CRITICAL(...) spdlog::critical(__VA_ARGS__)