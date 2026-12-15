#pragma once

#include <cstdint>
#include <string>
#include <boost/asio.hpp>

namespace nc {
boost::asio::awaitable<boost::asio::ip::tcp::socket> connect(std::string host, std::uint16_t port);
boost::asio::awaitable<void> receive(boost::asio::ip::tcp::socket& socket);
boost::asio::awaitable<void> send_keyboard(boost::asio::ip::tcp::socket& socket, bool shutdown_on_eof);
boost::asio::awaitable<boost::asio::ip::tcp::socket> wait_for_client(std::uint16_t port);
} //namespace nc
