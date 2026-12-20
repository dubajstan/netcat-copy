#include "nc/App.hpp"

#include <csignal>
#include <cstdio>
#include <exception>
#include <print>

#include <boost/asio.hpp>

#include "nc/Config.hpp"
#include "nc/Session.hpp"

namespace asio = boost::asio;

int nc::run(const Options& options) {
    int exit_code{exit_success};
    try {
        asio::io_context io;
        const bool is_client = options.listen_port == 0;
        asio::signal_set signals{io, SIGINT, SIGTERM};
        asio::cancellation_signal stop_session;
        signals.async_wait([&](boost::system::error_code error, int) {
            if (error == asio::error::operation_aborted) {
                return;
            }
            if (options.verbose) {
                std::println(stderr, "interrupted");
            }
            exit_code = exit_interrupted;
            stop_session.emit(asio::cancellation_type::terminal);
        });
        asio::co_spawn(io, is_client ? run_client(options) : run_server(options),
            asio::bind_cancellation_slot(stop_session.slot(), [&](std::exception_ptr error) {
                signals.cancel();
                if (error && exit_code != exit_interrupted) {
                    std::rethrow_exception(error);
                }
            }));
        io.run();
    } catch (const boost::system::system_error& error) {
        std::println(stderr, "error: {}", error.code().message());
        return exit_error;
    } catch (const std::exception& error) {
        std::println(stderr, "error: {}", error.what());
        return exit_error;
    }
    return exit_code;
}
