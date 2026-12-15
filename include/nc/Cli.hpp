#pragma once

#include <CLI/CLI.hpp>
#include "nc/Options.hpp"

namespace nc {
void configure_cli(CLI::App& app, Options& options);
}// namespace nc
