#include <gtest/gtest.h>

#include <chrono>
#include <csignal>
#include <cstdint>
#include <thread>

#include <boost/asio.hpp>

#include "nc/App.hpp"

namespace asio = boost::asio;
using asio::ip::tcp;

namespace {
// A port that nobody listens on.
std::uint16_t free_port() {
    asio::io_context io;
    return tcp::acceptor{io, {asio::ip::address_v4::loopback(), 0}}.local_endpoint().port();
}

TEST(AppTest, ReturnsOneWhenConnectionIsRefused) {
    nc::Options options;
    options.host = "127.0.0.1";
    options.port = free_port();

    EXPECT_EQ(nc::run(options), 1);
}

TEST(AppTest, ReturnsOneWhenPortIsInUse) {
    asio::io_context io;
    tcp::acceptor other{io, {tcp::v4(), 0}};
    nc::Options options;
    options.listen_port = other.local_endpoint().port();

    EXPECT_EQ(nc::run(options), 1);
}

TEST(AppTest, ReturnsOneHundredThirtyOnSigterm) {
    nc::Options options;
    options.listen_port = free_port();

    // Once the port accepts a connection, the signal handler is installed too.
    std::jthread interrupter{[port = options.listen_port](std::stop_token stop) {
        asio::io_context io;
        tcp::socket socket{io};
        boost::system::error_code error;
        do {
            std::this_thread::sleep_for(std::chrono::milliseconds{10});
            socket.close();
            socket.connect({asio::ip::address_v4::loopback(), port}, error);
        } while (error && !stop.stop_requested());
        if (!error) {
            std::raise(SIGTERM);
        }
    }};

    EXPECT_EQ(nc::run(options), 130);
}
} // namespace
