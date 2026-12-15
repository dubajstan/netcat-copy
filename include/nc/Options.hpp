#pragma once

#include <string>
#include <cstdint>

namespace nc{
struct Options {
    std::string host;
    std::uint16_t port{0};
    std::uint16_t listen_port{0}; // 0 - client mode
    bool verbose{false};
    bool shutdown_on_eof{false};
};
} //namespace nc
