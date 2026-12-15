#pragma once
#include <cstddef>

namespace nc {
constexpr std::size_t recv_buffer_size{64 * 1024};
constexpr std::size_t send_buffer_size{16 * 1024};
constexpr int port_count{65535};
} // namespace nc
