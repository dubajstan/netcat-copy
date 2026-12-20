#include "nc/Session.hpp"

#include <cstdio>
#include <print>

#include <boost/asio/experimental/awaitable_operators.hpp>

#include "nc/Connection.hpp"

namespace asio = boost::asio;
using namespace asio::experimental::awaitable_operators;

namespace nc {
asio::awaitable<void> run_client(Options options) {
    auto socket = co_await connect(options.host, options.port);
    if (options.verbose) {
        std::println(stderr, "connected");
    }
    co_await (receive(socket) && send_keyboard(socket, options.shutdown_on_eof));
}

asio::awaitable<void> run_server(Options options) {
    auto socket = co_await wait_for_client(options.listen_port);
    if (options.verbose) {
        std::println(stderr, "client connected");
    }
    co_await (receive(socket) && send_keyboard(socket, options.shutdown_on_eof));
}
} // namespace nc
