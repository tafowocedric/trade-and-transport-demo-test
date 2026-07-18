#include <spdlog/spdlog.h>
#include <signal.h>
#include "config/config.hpp"
#include "utils/logger.hpp"
#include "utils/dotenv_loader.hpp"
#include "server/http_server.hpp"

// Global flag for graceful shutdown
volatile std::sig_atomic_t g_should_stop = 0;

void signal_handler(int signal) {
    if (signal == SIGINT || signal == SIGTERM) {
        spdlog::info("Received shutdown signal");
        g_should_stop = 1;
    }
}

int main() {
    try {
        // Setup signal handlers
        std::signal(SIGINT, signal_handler);
        std::signal(SIGTERM, signal_handler);
        
        // Initialize logger
        Logger::init();

        // Load .env
        dotenv::load();

        // Load configuration
        auto config = Config::from_env();
        Logger::set_level(config.log_level);
        config.print();
        
        // Create and start server
        spdlog::info("🚀 Starting HTTP server...");
        HttpServer server(config);
        
        server.start();
        
        while (!g_should_stop) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        
        spdlog::info("Shutting down...");
        server.stop();
        
        spdlog::info("👋 Goodbye!");
        return 0;
        
    } catch (const std::exception& e) {
        spdlog::critical("❌ Fatal error: {}", e.what());
        return 1;
    }
}