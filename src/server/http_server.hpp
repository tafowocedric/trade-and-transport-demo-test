#pragma once

#include <boost/asio.hpp>
#include <boost/beast.hpp>
#include <memory>
#include <string>
#include <thread>
#include "config/config.hpp"

namespace net = boost::asio;
namespace beat = boost::beast;


class HttpServer {
public:
    explicit HttpServer(const Config &config);

    void start();
    void stop();

private:
    Config config_;
    net::io_context ioc_;
    std::unique_ptr<net::ip::tcp::acceptor> acceptor_;
    std::thread io_thread_;
    bool running_ = false;

    void handle_accept(boost::system::error_code ec, boost::asio::ip::tcp::socket socket);
};