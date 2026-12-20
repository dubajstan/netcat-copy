#pragma once
#include <cstddef>

namespace nc {
constexpr std::size_t recv_buffer_size{64 * 1024};
constexpr std::size_t send_buffer_size{16 * 1024};
constexpr int max_port{65535};

constexpr int exit_success{0};
constexpr int exit_error{1};
constexpr int exit_interrupted{130}; // 128 + SIGINT, as in a shell
} // namespace nc
