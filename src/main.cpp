#include <CLI/CLI.hpp>
#include <boost/asio.hpp>
#include <boost/asio/experimental/awaitable_operators.hpp>
#include <exception>
#include <print>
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
    co_await (receive(socket) && send_keyboard(socket));
}

asio::awaitable<void> run_server(nc::Options options) {
    auto socket = co_await wait_for_client(options.listen_port);
    if (options.verbose) {
        std::println(stderr, "client connected");
    }
    co_await (receive(socket) && send_keyboard(socket));
}
} // namespace nc



int main(int argc, char* argv[]) {
    CLI::App app{"nc - a tiny netcat clone"};
    argv = app.ensure_utf8(argv);
    nc::Options options;
    nc::configure_cli(app, options);

    CLI11_PARSE(app, argc, argv);

    try {
        asio::io_context io;
        const bool is_client = options.listen_port == 0;
        asio::co_spawn(
            io,
            is_client ? nc::run_client(options) : nc::run_server(options), [](std::exception_ptr error) {
                if (error) std::rethrow_exception(error);
            }
        );
        io.run();
    } catch (const boost::system::system_error& error) {
        std::println(stderr, "error: {}", error.code().message());
        return 1;
    } 
    catch (const std::exception& error) {
        std::println(stderr, "error: {}", error.what());
        return 1;
    }
    return 0;    
}
