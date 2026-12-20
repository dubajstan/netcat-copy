#include <gtest/gtest.h>

#include <array>
#include <chrono>
#include <future>
#include <stdexcept>
#include <string>

#include <boost/asio.hpp>
#include <fcntl.h>
#include <unistd.h>

#include "Redirect.hpp"
#include "nc/Session.hpp"

namespace asio = boost::asio;
using asio::ip::tcp;
using boost::system::error_code;

namespace {
class RelayTest : public testing::Test {
protected:
    RelayTest() {
        tcp::acceptor acceptor{io, {asio::ip::address_v4::loopback(), 0}};
        socket.connect(acceptor.local_endpoint());
        acceptor.accept(peer);

        if (::pipe(keyboard.data()) != 0) {
            throw std::runtime_error{"cannot create a pipe"};
        }
    }
    ~RelayTest() override {
        ::close(keyboard[0]);
        ::close(keyboard[1]);
    }

    error_code relay_error(int input, const char* output_path) {
        const int output = ::open(output_path, O_WRONLY);
        error_code code;
        std::string other_error;
        {
            Redirect redirect_input{STDIN_FILENO, input};
            Redirect redirect_output{STDOUT_FILENO, output};
            auto result = asio::co_spawn(io, nc::relay(socket, false), asio::use_future);
            io.run_for(std::chrono::seconds{5});
            try {
                if (result.wait_for(std::chrono::seconds{0}) != std::future_status::ready) {
                    throw std::runtime_error{"relay did not finish in time"};
                }
                result.get();
            } catch (const boost::system::system_error& error) {
                code = error.code();
            } catch (const std::exception& error) {
                other_error = error.what();
            }
        }
        ::close(output);
        EXPECT_EQ(other_error, "");
        return code;
    }

    asio::io_context io;
    tcp::socket socket{io};
    tcp::socket peer{io};
    std::array<int, 2> keyboard{};
};

TEST_F(RelayTest, ReportsFullDiskWhileWaitingForKeyboard) {
    asio::write(peer, asio::buffer("hello", 5));

    EXPECT_EQ(relay_error(keyboard[0], "/dev/full"), boost::system::errc::no_space_on_device);
}

TEST_F(RelayTest, ReportsConnectionReset) {
    peer.set_option(asio::socket_base::linger{true, 0});
    peer.close();

    EXPECT_EQ(relay_error(keyboard[0], "/dev/null"), asio::error::connection_reset);
}

TEST_F(RelayTest, ReportsFullDiskWhileSendingIsStuck) {
    const int zeros = ::open("/dev/zero", O_RDONLY);
    ASSERT_NE(zeros, -1);
    asio::steady_timer timer{io, std::chrono::milliseconds{200}};
    timer.async_wait([&](error_code) { asio::write(peer, asio::buffer("hello", 5)); });

    EXPECT_EQ(relay_error(zeros, "/dev/full"), boost::system::errc::no_space_on_device);
    ::close(zeros);
}

TEST_F(RelayTest, ReportsSendErrorWhileWaitingForNetwork) {
    socket.shutdown(tcp::socket::shutdown_send);
    ASSERT_EQ(::write(keyboard[1], "hello", 5), 5);

    EXPECT_EQ(relay_error(keyboard[0], "/dev/null"), asio::error::broken_pipe);
}

TEST_F(RelayTest, FinishesWithoutErrorWhenBothSidesEnd) {
    const int empty = ::open("/dev/null", O_RDONLY);
    ASSERT_NE(empty, -1);
    peer.close();

    EXPECT_EQ(relay_error(empty, "/dev/null"), error_code{});
    ::close(empty);
}
}
