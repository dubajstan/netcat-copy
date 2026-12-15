#include <CLI/CLI.hpp>
#include <boost/asio.hpp>
#include <boost/asio/experimental/awaitable_operators.hpp>
#include <exception>
#include <print>
#include <csignal>
#include "nc/Connection.hpp"
#include "nc/Cli.hpp"

namespace asio = boost::asio;
using namespace asio::experimental::awaitable_operators;

namespace nc {
asio::awaitable<void> run_client(nc::Options options) {
    auto socket = co_await connect(options.host, options.port);
    if (options.verbose) {
        std::println(stderr, "connected");
    }
    co_await (receive(socket) && send_keyboard(socket, options.shutdown_on_eof));
}

asio::awaitable<void> run_server(nc::Options options) {
    auto socket = co_await wait_for_client(options.listen_port);
    if (options.verbose) {
        std::println(stderr, "client connected");
    }
    co_await (receive(socket) && send_keyboard(socket, options.shutdown_on_eof));
}
} // namespace nc



int main(int argc, char* argv[]) {
    CLI::App app{"nc - a tiny netcat clone"};
    argv = app.ensure_utf8(argv);
    nc::Options options;
    nc::configure_cli(app, options);

    CLI11_PARSE(app, argc, argv);

    int exit_code{0};
    try {
        asio::io_context io;
        const bool is_client = options.listen_port == 0;
        asio::signal_set signals{io, SIGINT, SIGTERM};
        signals.async_wait([&](boost::system::error_code error, int) {
            if (error == asio::error::operation_aborted) {
                return;
            }
            if (options.verbose) {
                std::println(stderr, "interrupted");
            }
            exit_code = 130;
            io.stop();
        });
        asio::co_spawn(io, is_client ? nc::run_client(options) : nc::run_server(options),
            [&signals](std::exception_ptr error) {
                signals.cancel();
                if (error) std::rethrow_exception(error);
            });
        io.run();
    } catch (const boost::system::system_error& error) {
        std::println(stderr, "error: {}", error.code().message());
        return 1;
    } 
    catch (const std::exception& error) {
        std::println(stderr, "error: {}", error.what());
        return 1;
    }
    return exit_code;    
}
