#pragma once

#include <functional>
#include <system_error>

#include <asio.hpp>
#include <raptor_connection.h>
#include <network_io.h>

namespace raptor {
    using tcp = asio::ip::tcp;

    class RaptorServer {
    public:
        using ConnectHandler = std::function<void(RaptorConnection::pointer)>;

        RaptorServer(asio::io_context& io, ConnectHandler on_connect, unsigned short port = PORT);
        RaptorServer(const RaptorServer&) = delete;
        RaptorServer& operator=(const RaptorServer&) = delete;

    private:
        void start_accept();
        void handle_accept(RaptorConnection::pointer connection, const std::error_code& error);

        asio::io_context& io_;
        tcp::acceptor acceptor_;
        ConnectHandler on_connect_;
    };
}