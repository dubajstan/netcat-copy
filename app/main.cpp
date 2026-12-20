#include <CLI/CLI.hpp>

#include "nc/App.hpp"
#include "nc/Cli.hpp"
#include "nc/Options.hpp"

int main(int argc, char* argv[]) {
    CLI::App app{"nc - a tiny netcat clone"};
    argv = app.ensure_utf8(argv);
    nc::Options options;
    nc::configure_cli(app, options);

    CLI11_PARSE(app, argc, argv);

    return nc::run(options);
}
