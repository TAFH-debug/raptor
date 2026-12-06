#pragma once

#include <functional>
#include <string>
#include <system_error>
#include <utility>

#include <asio.hpp>
#include <raptor_connection.h>
#include <network_io.h>

namespace raptor {
    using tcp = asio::ip::tcp;

    class RaptorClient {
    public:
        using ConnectHandler = std::function<void(std::error_code, RaptorConnection::pointer)>;

        explicit RaptorClient(asio::io_context& io);
        RaptorClient(const RaptorClient&) = delete;
        RaptorClient& operator=(const RaptorClient&) = delete;

        void connect(const std::string& host, unsigned short port, ConnectHandler handler);
        void connect(const std::string& host, ConnectHandler handler) { connect(host, PORT, std::move(handler)); }

    private:
        asio::io_context& io_;
        tcp::resolver resolver_;
    };
}