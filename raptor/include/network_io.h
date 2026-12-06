#pragma once

#include <array>
#include <chrono>
#include <concepts>
#include <cstdint>
#include <system_error>
#include <type_traits>
#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <string>

#include <serializable.h>
#include <binary_io.h>
#include <message.h>

namespace raptor {

    constexpr unsigned short PORT = 5555;

    constexpr std::uint32_t MAX_MESSAGE_SIZE = 16 * 1024 * 1024;

    constexpr std::chrono::milliseconds DEFAULT_RPC_TIMEOUT{10'000};

    enum class RpcError {
        UnknownRoute = 1,
        HandlerFailed,
    };

    const std::error_category& rpc_category();
    inline std::error_code make_error_code(RpcError e) { return {static_cast<int>(e), rpc_category()}; }

    template <class T>
    concept Payload = std::derived_from<T, Serializable> && std::default_initializable<T>;

    constexpr std::array<unsigned char, 3> RAPTOR_HEADER = {0x23, 0x41, 0x32};
    constexpr std::array<unsigned char, 3> RAPTOR_VERSION = {0x00, 0x00, 0x01};

    constexpr std::size_t MAX_REASON = 1024;

    inline void encode_len(std::uint32_t len, char* buf) {
        for (std::size_t i = 0; i < kLenWidth; ++i)
            buf[i] = static_cast<char>((len >> (8 * i)) & 0xFF);
    }

    inline std::uint32_t decode_len(const unsigned char* buf) {
        std::uint32_t len = 0;
        for (std::size_t i = 0; i < kLenWidth; ++i)
            len |= std::uint32_t{buf[i]} << (8 * i);
        return len;
    }

    template <class WriteBody>
    std::string make_frame(const std::string& route, MessageType type, std::uint32_t id, WriteBody&& write_body) {
        std::ostringstream os;
        os.write("\0\0\0\0", kLenWidth);
        write_string(os, route);
        write_int<std::uint8_t>(os, type);
        write_int<std::uint32_t>(os, id);
        write_body(os);

        std::string frame = std::move(os).str();
        const std::size_t payload_size = frame.size() - kLenWidth;
        if (payload_size > MAX_MESSAGE_SIZE)
            throw std::runtime_error("RaptorError: message too large");
        encode_len(static_cast<std::uint32_t>(payload_size), frame.data());
        return frame;
    }

    inline std::string make_failure(std::uint32_t id, RpcError code, std::string reason) {
        if (reason.size() > MAX_REASON) reason.resize(MAX_REASON);
        std::replace(reason.begin(), reason.end(), '\0', ' ');
        return make_frame({}, MessageType::FAILURE, id, [&](std::ostream& os) {
            write_int<std::uint8_t>(os, static_cast<std::uint8_t>(code));
            write_string(os, reason);
        });
    }

    class RpcCategory final : public std::error_category {
    public:
        const char* name() const noexcept override { return "raptor.rpc"; }

        std::string message(int ev) const override {
            switch (static_cast<RpcError>(ev)) {
                case RpcError::UnknownRoute: return "no handler for this route";
                case RpcError::HandlerFailed: return "remote handler failed";
            }
            return "unknown rpc error";
        }
    };

    inline const std::error_category& rpc_category() {
        static const RpcCategory category;
        return category;
    }
}

template <>
struct std::is_error_code_enum<raptor::RpcError> : std::true_type {};
