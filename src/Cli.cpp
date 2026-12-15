#include "nc/Cli.hpp"

#include "nc/Config.hpp"


void nc::configure_cli(CLI::App& app, Options& options) {
    app.add_option("host", options.host, "Host to connect to");
    app.add_option("port", options.port, "Port to connect to")
        ->check(CLI::Range(1, nc::max_port));
    app.add_option("-l,--listen", options.listen_port, "Listen on PORT instead of connecting")
        ->check(CLI::Range(1, nc::max_port))
        ->excludes("host")
        ->excludes("port");
    app.add_flag("-v,--verbose", options.verbose, "Print connection info to stderr");
    app.add_flag("-N", options.shutdown_on_eof, "Shut down the network socket after EOF on stdin");

    app.callback([&options] {
        const bool client_mode = options.listen_port == 0;
        if (client_mode and (options.host.empty() or options.port == 0)) {
            throw CLI::ValidationError("host and port are required (or use -l PORT)");
        }
    });    
}
