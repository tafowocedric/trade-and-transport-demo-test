#include <spdlog/spdlog.h>
#include <nlohmann/json.hpp>
#include "http_session.hpp"
#include "utils/logger.hpp"
#include "errors/api_error.hpp"

HttpSession::HttpSession(net::ip::tcp::socket socket) : socket_(std::move(socket)) {}

void HttpSession::start() {
    read_request();
}

void HttpSession::close() {
    beat::error_code ec;
    socket_.shutdown(net::ip::tcp::socket::shutdown_both, ec);
    if (ec) {
        spdlog::error("Error shutting down socket: {}", ec.message());
    }
    socket_.close(ec);
    if (ec) {
        spdlog::error("Error closing socket: {}", ec.message());
    }
}

void HttpSession::read_request() {
    auto self(shared_from_this());

    http::async_read(socket_, buffer_, request_,
        [this, self](boost::system::error_code ec, std::size_t) {
            if (!ec) {
                process_request();
            } else {
                spdlog::error("Error reading request: {}", ec.message());
                close();
            }
        });
}

void HttpSession::process_request() {
    spdlog::info("{} {} {}", request_.method_string(), request_.target(), request_.version());

    if (request_.method() == http::verb::post && request_.target() == "/auth/register") {
        handle_register_request();
    } else {
        send_error_response(http::status::bad_request, "invalid_request", "Недопустимый метод или маршрут запроса");
    }
}

void HttpSession::handle_register_request() {
    try {
        auto handler = RegisterHandler();
        auto response_json = handler.handle(request_.body());

        response_ = http::response<http::string_body>{http::status::ok, request_.version()};
        response_.set(http::field::server, "AuthService");
        response_.set(http::field::content_type, "application/json");
        response_.body() = response_json;
        response_.prepare_payload();

        auto self(shared_from_this());
        http::async_write(socket_, response_,
            [this, self](boost::system::error_code ec, std::size_t) {
                if (ec) {
                    spdlog::error("Error writing response: {}", ec.message());
                }
                close();
            });

    } catch (const ApiError &e) {
        spdlog::error("Error processing registration request: {}", e.what());
        send_error_response(static_cast<http::status>(e.http_status()), e.error_code(), e.what(), e.field());
    } catch (const std::exception &e) {
        spdlog::error("Error processing registration request: {}", e.what());
        send_error_response(http::status::internal_server_error, "server_error", "Внутренняя ошибка сервера");
    }
}

void HttpSession::send_response(http::status status, const std::string& body) {
    response_ = http::response<http::string_body>{status, request_.version()};
    response_.set(http::field::server, "AuthService");
    response_.set(http::field::content_type, "application/json");

    response_.body() = body;
    response_.prepare_payload();

    auto self(shared_from_this());
    http::async_write(socket_, response_,
        [this, self](boost::system::error_code ec, std::size_t) {
            if (ec) {
                spdlog::error("Error writing response: {}", ec.message());
            }
            close();
        });
}

void HttpSession::send_error_response(http::status status, const std::string& error_code, const std::string& message, const std::string& field) {
    response_ = http::response<http::string_body>{status, request_.version()};
    response_.set(http::field::server, "AuthService");
    response_.set(http::field::content_type, "application/json");

    nlohmann::json body;
    body["error_code"] = error_code;
    body["message"] = message;
    if (!field.empty()) {
        body["field"] = field;
    }
    response_.body() = body.dump();
    response_.prepare_payload();

    auto self(shared_from_this());
    http::async_write(socket_, response_,
        [this, self](boost::system::error_code ec, std::size_t) {
            if (ec) {
                spdlog::error("Error writing error response: {}", ec.message());
            }
            close();
        });
}