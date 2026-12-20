#pragma once

#include <boost/asio.hpp>

#include "nc/Options.hpp"

namespace nc {
boost::asio::awaitable<void> relay(boost::asio::ip::tcp::socket& socket, bool shutdown_on_eof);
boost::asio::awaitable<void> run_client(Options options);
boost::asio::awaitable<void> run_server(Options options);
}
