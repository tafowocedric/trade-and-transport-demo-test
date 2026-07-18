#pragma once

#include <boost/asio.hpp>
#include <boost/beast.hpp>
#include <memory>
#include <boost/beast/http.hpp>
#include "handlers/register_handler.hpp"

namespace net = boost::asio;
namespace beat = boost::beast;
namespace http = boost::beast::http;

class HttpSession : public std::enable_shared_from_this<HttpSession> {
public:
    explicit HttpSession(net::ip::tcp::socket socket);

    void start();
    void close();

private:
    net::ip::tcp::socket socket_;
    beat::flat_buffer buffer_;
    http::request<http::string_body> request_;
    http::response<http::string_body> response_;

    void read_request();
    void process_request();
    void handle_register_request();
    void send_response(http::status status, const std::string& body);
    void send_error_response(http::status status, const std::string& error_code, const std::string& message, const std::string& field = "");
};