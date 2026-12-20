#include "nc/Session.hpp"

#include <cstdio>
#include <print>
#include <utility>

#include <boost/asio/experimental/awaitable_operators.hpp>

#include "nc/Connection.hpp"

namespace asio = boost::asio;
using namespace asio::experimental::awaitable_operators;

namespace {
asio::awaitable<void> ignore_cancellation(asio::awaitable<void> direction) {
    try {
        co_await std::move(direction);
    } catch (const boost::system::system_error& error) {
        if (error.code() != asio::error::operation_aborted) {
            throw;
        }
    }
}
}

namespace nc {
asio::awaitable<void> relay(asio::ip::tcp::socket& socket, bool shutdown_on_eof) {
    co_await (ignore_cancellation(receive(socket))
        && ignore_cancellation(send_keyboard(socket, shutdown_on_eof)));
}

asio::awaitable<void> run_client(Options options) {
    auto socket = co_await connect(options.host, options.port);
    if (options.verbose) {
        std::println(stderr, "connected");
    }
    co_await relay(socket, options.shutdown_on_eof);
}

asio::awaitable<void> run_server(Options options) {
    auto socket = co_await wait_for_client(options.listen_port);
    if (options.verbose) {
        std::println(stderr, "client connected");
    }
    co_await relay(socket, options.shutdown_on_eof);
}
}
