# nc: a tiny netcat clone

A small TCP version of `netcat`, written to learn **C++23 coroutines** and
**Boost.Asio**. It connects to a server, or waits for a client, and then copies
data in both directions:

- standard input goes to the network
- the network goes to standard output

## Requirements

- A C++23 compiler (tested with Clang 21 and GCC 15)
- CMake 4.2.3 or newer, and Ninja
- Boost 1.90 or newer (only the header-only Boost.Asio is used)
- Internet access on the first build, to download
  [CLI11](https://github.com/CLIUtils/CLI11) and, for Debug builds,
  [GoogleTest](https://github.com/google/googletest) (unless CMake finds it
  installed)

## Building

There are two CMake presets. Their names are case-sensitive:

| Preset | Program | Tests |
|---|---|---|
| `Release` | `build/Release/nc` | not built |
| `Debug` | `build/Debug/nc` | built |

```bash
cmake --preset Release
cmake --build --preset Release
```

## Testing

The tests use GoogleTest and are built only with the `Debug` preset:

```bash
cmake --preset Debug
cmake --build --preset Debug
ctest --preset Debug
```

They cover the command-line options, the network coroutines (using real
connections on localhost), both directions together, and the exit codes for errors and `SIGTERM`.
To build them with another preset, add `-DBUILD_TESTS=ON`.

## Usage

```
nc [-v] [-N] HOST PORT      connect to HOST on PORT
nc [-v] [-N] -l PORT        wait for one client on PORT
```

| Option | Meaning |
|---|---|
| `-l`, `--listen PORT` | Listen on PORT instead of connecting |
| `-N` | Shut down the network socket after EOF on stdin (see "Half-close") |
| `-v`, `--verbose` | Print connection info to stderr |
| `-h`, `--help` | Show help |

`-l` can't be combined with HOST or PORT.

During a connection, only received data is written to stdout. Messages and
errors go to stderr, so they never mix with redirected output. (`--help` prints
to stdout.)

## Examples

Chat between two terminals:

```bash
./build/Release/nc -v -l 9000           # terminal 1
./build/Release/nc -v localhost 9000    # terminal 2, then type in both
```

Copy a file over the network. The sender needs `-N`, so the receiver learns
that the file is complete:

```bash
./build/Release/nc -l 9000 < /dev/null > copy.bin       # receiving side
./build/Release/nc -N localhost 9000 < big-file.bin     # sending side
cmp copy.bin big-file.bin                       # no output: identical
```

Count the bytes you send:

```bash
/usr/bin/nc -l 127.0.0.1 9000 < /dev/null | wc -c    # terminal 1
echo hello | ./build/Release/nc -N localhost 9000             # terminal 2; terminal 1 prints 6
```

Send an HTTP request:

```bash
printf 'GET / HTTP/1.0\r\nHost: example.com\r\n\r\n' | ./build/Release/nc example.com 80
```

Don't use `-N` here: many web servers, example.com included, close the
connection without answering when they see a half-close.

## How it works

All coroutines run on **one thread**, in one `boost::asio::io_context`. (Asio
itself uses a helper thread to resolve host names.)

| Coroutine | Job |
|---|---|
| `connect` | Resolve the host name and try each address until one connects |
| `wait_for_client` | Accept one client on the given port |
| `run_client`, `run_server` | Connect or accept, then call `relay` |
| `relay` | Copy data in both directions until both are finished |
| `receive` | Network to stdout, until the other side stops sending |
| `send_keyboard` | Stdin to network; at end of input, with `-N`, it half-closes the socket |

After connecting, both directions run at the same time:

```cpp
co_await (ignore_cancellation(receive(socket))
    && ignore_cancellation(send_keyboard(socket, shutdown_on_eof)));
```

If one direction fails, `&&` cancels the other. `ignore_cancellation` lets the
cancelled one end quietly, so `nc` reports the original error.

### Half-close

With `-N`, when stdin ends (end of a file, or Ctrl+D in a terminal), `nc`
calls `shutdown(shutdown_send)`. That tells the other side "I have nothing
more to send", while the connection stays open for receiving.

No setting works for every server, so it's a flag, as in the system `nc`:

| Server | Use `-N`? |
|---|---|
| Waits for the end of the data (`wc -c`, file receivers, `nc -l`) | **Yes**, or it waits forever |
| Many web servers | **No**, or they close without answering |

Without `-N`, `nc` stops reading stdin but leaves the connection fully open.

Normally, the program ends when **both** directions are finished, so one side
can finish sending before the other. An error in either direction ends both.

### Ctrl+C

A `signal_set` waits for `SIGINT` and `SIGTERM`. On a signal, a
`cancellation_signal` cancels whatever the coroutines are waiting for. They
finish normally, and their sockets are closed by their destructors.

## Exit codes

| Code | Meaning |
|---|---|
| 0 | Success |
| 1 | Error, such as connection refused, port in use or a full disk |
| 105 | HOST or PORT missing, or a port that isn't a number from 1 to 65535 |
| 108 | `-l` combined with HOST or PORT |
| 109 | Unknown option or extra argument |
| 114 | `-l` without a port |
| 130 | Interrupted by Ctrl+C or `SIGTERM` |

Codes 105 to 114 come from CLI11. If the program reading `nc`'s output exits
early (as in `nc ... | head`), `nc` can be killed by `SIGPIPE`, which the shell
reports as 141.

## Known limitations

- TCP only; no UDP yet.
- Listen mode accepts one client, then exits.
- Listen mode uses IPv4 on all interfaces (`0.0.0.0`), so other computers on
  your network may be able to connect while it runs.
- If the other side closes the connection while stdin is still open, `nc` keeps
  running. It exits at end of input (Ctrl+D), or with an error such as
  `Broken pipe` after you send another line or two.
- No timeouts: connecting to an unreachable host waits for the system's
  timeout.

## Project layout

```
app/main.cpp                parses the options and calls nc::run
include/nc/                 headers
  App.hpp                   event loop, Ctrl+C, exit codes
  Cli.hpp                   command-line options (CLI11)
  Config.hpp                constants
  Connection.hpp            network coroutines
  Options.hpp               parsed options
  Session.hpp               client and server sessions
src/                        the nc_core static library: everything except main
tests/                      GoogleTest tests
CMakePresets.json           Debug and Release presets
```
