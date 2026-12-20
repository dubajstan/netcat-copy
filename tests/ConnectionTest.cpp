#include <gtest/gtest.h>

#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <future>
#include <stdexcept>
#include <string>
#include <utility>

#include <boost/asio.hpp>
#include <fcntl.h>
#include <unistd.h>

#include "nc/Connection.hpp"

namespace asio = boost::asio;
using asio::ip::tcp;

namespace {
const tcp::endpoint any_free_port{asio::ip::address_v4::loopback(), 0};

// Points a descriptor (stdin or stdout) at another file; the destructor undoes it.
class Redirect {
public:
    Redirect(int target, int source) : target_{target}, saved_{::dup(target)} {
        std::fflush(stdout); // keep GoogleTest's own output out of the file
        ::dup2(source, target_);
    }
    ~Redirect() {
        ::dup2(saved_, target_);
        ::close(saved_);
    }
    Redirect(const Redirect&) = delete;
    Redirect& operator=(const Redirect&) = delete;

private:
    int target_;
    int saved_;
};

// A temporary file, deleted automatically when closed.
class TempFile {
public:
    explicit TempFile(const std::string& content = "") : file_{std::tmpfile()} {
        if (file_ == nullptr) {
            throw std::runtime_error{"cannot create a temporary file"};
        }
        std::fwrite(content.data(), 1, content.size(), file_);
        std::rewind(file_);
    }
    ~TempFile() { std::fclose(file_); }
    TempFile(const TempFile&) = delete;
    TempFile& operator=(const TempFile&) = delete;

    int descriptor() const { return ::fileno(file_); }

    std::string content() {
        std::rewind(file_);
        std::string result;
        std::array<char, 4096> buffer;
        while (const auto count = std::fread(buffer.data(), 1, buffer.size(), file_)) {
            result.append(buffer.data(), count);
        }
        return result;
    }

private:
    std::FILE* file_;
};

class ConnectionTest : public testing::Test {
protected:
    // Runs a coroutine to the end. Rethrows its exception, and throws if it hangs.
    template <typename Coroutine>
    void run(Coroutine coroutine) {
        auto result = asio::co_spawn(io, std::move(coroutine), asio::use_future);
        io.restart();
        io.run_for(std::chrono::seconds{5});
        if (result.wait_for(std::chrono::seconds{0}) != std::future_status::ready) {
            throw std::runtime_error{"coroutine did not finish in time"};
        }
        result.get();
    }

    // Connects `socket` (used by nc) with `peer` (the other side).
    void connect_pair() {
        tcp::acceptor acceptor{io, any_free_port};
        socket.connect(acceptor.local_endpoint());
        acceptor.accept(peer);
    }

    // A port that nobody listens on.
    std::uint16_t free_port() {
        return tcp::acceptor{io, any_free_port}.local_endpoint().port();
    }

    asio::io_context io;
    tcp::socket socket{io};
    tcp::socket peer{io};
};

TEST_F(ConnectionTest, ConnectReachesListeningServer) {
    tcp::acceptor acceptor{io, any_free_port};
    const auto port = acceptor.local_endpoint().port();

    run([&]() -> asio::awaitable<void> {
        auto client = co_await nc::connect("127.0.0.1", port);
        EXPECT_EQ(client.remote_endpoint().port(), port);
    });
}

TEST_F(ConnectionTest, ConnectThrowsWhenNobodyListens) {
    const auto port = free_port();

    try {
        run([&]() -> asio::awaitable<void> { co_await nc::connect("127.0.0.1", port); });
        FAIL() << "expected an exception";
    } catch (const boost::system::system_error& error) {
        EXPECT_EQ(error.code(), asio::error::connection_refused);
    }
}

TEST_F(ConnectionTest, WaitForClientAcceptsConnection) {
    const auto port = free_port();
    bool accepted = false;

    asio::co_spawn(io, [&]() -> asio::awaitable<void> {
        auto client = co_await nc::wait_for_client(port);
        accepted = client.is_open();
    }, asio::detached);
    io.poll(); // start listening before the client connects

    run([&]() -> asio::awaitable<void> { co_await nc::connect("127.0.0.1", port); });
    EXPECT_TRUE(accepted);
}

TEST_F(ConnectionTest, ReceiveWritesEverythingToStdout) {
    connect_pair();
    const std::string data(200'000, 'a'); // more than one receive buffer
    TempFile output;

    {
        Redirect redirect{STDOUT_FILENO, output.descriptor()};
        asio::co_spawn(io, [&]() -> asio::awaitable<void> {
            co_await asio::async_write(peer, asio::buffer(data));
            peer.close();
        }, asio::detached);
        run([&] { return nc::receive(socket); });
    }

    EXPECT_TRUE(output.content() == data); // EXPECT_EQ would print 200 000 characters
}

// A small pipe fills up quickly, like a slow terminal, so writes are only partial.
TEST_F(ConnectionTest, ReceiveWaitsForSlowOutput) {
    connect_pair();
    const std::string data(200'000, 'a');
    std::array<int, 2> pipe_ends{};
    ASSERT_EQ(::pipe(pipe_ends.data()), 0);
    asio::posix::stream_descriptor reader{io, pipe_ends[0]};
    asio::posix::stream_descriptor writer{io, pipe_ends[1]};
    ASSERT_NE(::fcntl(pipe_ends[1], F_SETPIPE_SZ, 4096), -1);

    std::string received(data.size(), '\0');
    {
        Redirect redirect{STDOUT_FILENO, pipe_ends[1]};
        asio::co_spawn(io, [&]() -> asio::awaitable<void> {
            co_await asio::async_write(peer, asio::buffer(data));
            peer.close();
        }, asio::detached);
        asio::co_spawn(io, [&] { return nc::receive(socket); }, asio::detached);
        run([&]() -> asio::awaitable<void> {
            co_await asio::async_read(reader, asio::buffer(received), asio::use_awaitable);
        });
    }

    EXPECT_TRUE(received == data);
}

TEST_F(ConnectionTest, ReceiveReportsWriteErrors) {
    connect_pair();
    asio::write(peer, asio::buffer("hello", 5));
    peer.close();

    const int full = ::open("/dev/full", O_WRONLY);
    ASSERT_NE(full, -1);
    boost::system::error_code code;
    {
        Redirect redirect{STDOUT_FILENO, full};
        try {
            run([&] { return nc::receive(socket); });
        } catch (const boost::system::system_error& error) {
            code = error.code();
        }
    }
    ::close(full);

    EXPECT_EQ(code, boost::system::errc::no_space_on_device);
}

TEST_F(ConnectionTest, SendKeyboardWithShutdownSendsDataThenEof) {
    connect_pair();
    TempFile input{"hello"};
    {
        Redirect redirect{STDIN_FILENO, input.descriptor()};
        run([&] { return nc::send_keyboard(socket, true); });
    }

    std::string received;
    run([&]() -> asio::awaitable<void> {
        auto [error, count] = co_await asio::async_read(peer, asio::dynamic_buffer(received), asio::as_tuple);
        EXPECT_EQ(error, asio::error::eof);
    });
    EXPECT_EQ(received, "hello");
}

TEST_F(ConnectionTest, SendKeyboardWithoutShutdownKeepsConnectionOpen) {
    connect_pair();
    TempFile input{"hello"};
    {
        Redirect redirect{STDIN_FILENO, input.descriptor()};
        run([&] { return nc::send_keyboard(socket, false); });
    }

    std::string received(5, '\0');
    run([&]() -> asio::awaitable<void> {
        co_await asio::async_read(peer, asio::buffer(received), asio::use_awaitable);
    });
    EXPECT_EQ(received, "hello");

    // No more data, but no EOF either: the connection is still open.
    peer.non_blocking(true);
    char extra{};
    boost::system::error_code error;
    peer.read_some(asio::buffer(&extra, 1), error);
    EXPECT_EQ(error, asio::error::would_block);
}
} // namespace
