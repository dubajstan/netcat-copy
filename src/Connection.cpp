#include "nc/Connection.hpp"
#include "nc/Config.hpp"

#include <array>
#include <unistd.h>

namespace asio = boost::asio;
using asio::ip::tcp;

namespace nc {
asio::awaitable<tcp::socket> connect(std::string host, std::uint16_t port) {
    auto executor = co_await asio::this_coro::executor;
    tcp::resolver resolver{executor};
    auto endpoints = co_await resolver.async_resolve(host, std::to_string(port));

    tcp::socket socket{executor};
    co_await asio::async_connect(socket, endpoints);
    co_return socket;
}

asio::awaitable<void> receive(tcp::socket& socket) {
    asio::posix::stream_descriptor output{co_await asio::this_coro::executor, ::dup(STDOUT_FILENO)};
    std::array<char, recv_buffer_size> buffer;
    while (true) {
        auto [error, count] = co_await socket.async_read_some(asio::buffer(buffer), asio::as_tuple);
        if (error == asio::error::eof) {
            co_return;
        }
        if (error) {
            throw boost::system::system_error{error};
        }
        co_await asio::async_write(output, asio::buffer(buffer, count));
    }
}

asio::awaitable<void> send_keyboard(tcp::socket& socket, bool shutdown_on_eof) {
    asio::posix::stream_descriptor keyboard{co_await asio::this_coro::executor, ::dup(STDIN_FILENO)};
    std::array<char, send_buffer_size> buffer;
    while (true) {
        auto [error, count] = co_await keyboard.async_read_some(asio::buffer(buffer), asio::as_tuple);
        if (error == asio::error::eof) {
            if (shutdown_on_eof) {
                socket.shutdown(tcp::socket::shutdown_send);
            }
            co_return;
        }
        if (error) {
            throw boost::system::system_error{error};
        }
        co_await asio::async_write(socket, asio::buffer(buffer, count));
    }
}

asio::awaitable<tcp::socket> wait_for_client(std::uint16_t port) {
    auto executor = co_await asio::this_coro::executor;
    tcp::acceptor acceptor{executor, tcp::endpoint{tcp::v4(), port}};
    auto socket = co_await acceptor.async_accept();
    co_return socket;
}
}
