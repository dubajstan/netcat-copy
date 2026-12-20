#pragma once

#include <boost/asio.hpp>

#include "nc/Options.hpp"

namespace nc {
// Connects to a server and copies data in both directions.
boost::asio::awaitable<void> run_client(Options options);
// Waits for one client and copies data in both directions.
boost::asio::awaitable<void> run_server(Options options);
} // namespace nc
