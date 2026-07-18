#include <spdlog/spdlog.h>
#include "http_server.hpp"
#include "utils/logger.hpp"
#include "http_session.hpp"

HttpServer::HttpServer(const Config &config): config_(config), ioc_(1), running_(false) {}

void HttpServer::start() {
    try {
        // Create an acceptor to listen for incoming connections
        auto endpoint = net::ip::tcp::endpoint(net::ip::tcp::v4(), static_cast<unsigned short>(config_.server_port));
        acceptor_ = std::make_unique<net::ip::tcp::acceptor>(ioc_, endpoint);

        spdlog::info("HTTP server started on port {}", config_.server_port);
        running_ = true;

        acceptor_->async_accept(
            [this](boost::system::error_code ec, boost::asio::ip::tcp::socket socket) {
                handle_accept(ec, std::move(socket));
            }
        );

        spdlog::info("HTTP server is running: http://localhost:{}/", config_.server_port);
        io_thread_ = std::thread([this]() { ioc_.run(); });
    } catch (const std::exception &e) {
        spdlog::error("Error starting HTTP server: {}", e.what());
    }
}

void HttpServer::stop() {
    if (running_) {
        spdlog::info("Stopping HTTP server...");

        if (acceptor_) {
            acceptor_->close();
        }

        ioc_.stop();
        running_ = false;

        if (io_thread_.joinable()) {
            io_thread_.join();
        }

        spdlog::info("HTTP server stopped.");
    }
}

void HttpServer::handle_accept(boost::system::error_code ec, boost::asio::ip::tcp::socket socket) {
    if (!running_) {
        return;
    }

    if (!ec) {
        spdlog::info("Accepted new connection from {}", socket.remote_endpoint().address().to_string());
        auto session = std::make_shared<HttpSession>(std::move(socket));
        session->start();
    } else {
        spdlog::error("Error accepting connection: {}", ec.message());
    }

    // Continue accepting new connections
    if (acceptor_ && acceptor_->is_open()) {
        acceptor_->async_accept(
            [this](boost::system::error_code ec, boost::asio::ip::tcp::socket socket) {
                handle_accept(ec, std::move(socket));
            }
        );
    }
}
