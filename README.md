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
- Internet access on the first build, to download [CLI11](https://github.com/CLIUtils/CLI11)

## Building

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

The program is built as `build/nc`.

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

Only data is written to stdout. Messages and errors go to stderr, so output
can be redirected into a file safely.

## Examples

Chat between two terminals:

```bash
./build/nc -v -l 9000           # terminal 1
./build/nc -v localhost 9000    # terminal 2, then type in both
```

Copy a file over the network. The sender needs `-N`, so the receiver learns
that the file is complete:

```bash
./build/nc -l 9000 < /dev/null > copy.bin       # receiving side
./build/nc -N localhost 9000 < big-file.bin     # sending side
cmp copy.bin big-file.bin                       # no output: identical
```

Count the bytes you send:

```bash
/usr/bin/nc -l 127.0.0.1 9000 < /dev/null | wc -c    # terminal 1
echo hello | ./build/nc -N localhost 9000             # terminal 2; terminal 1 prints 6
```

Send an HTTP request:

```bash
printf 'GET / HTTP/1.0\r\nHost: example.com\r\n\r\n' | ./build/nc example.com 80
```

Don't use `-N` here: many web servers, example.com included, close the
connection without answering when they see a half-close.

## How it works

Everything runs on **one thread**, in one `boost::asio::io_context`.

| Coroutine | Job |
|---|---|
| `connect` | Resolve the host name and try each address until one connects |
| `wait_for_client` | Accept one client on the given port |
| `receive` | Network to stdout, until the other side stops sending |
| `send_keyboard` | Stdin to network; at end of input, with `-N`, it half-closes the socket |

After connecting, both directions run at the same time:

```cpp
co_await (receive(socket) && send_keyboard(socket, options.shutdown_on_eof));
```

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

The program ends when **both** directions are finished. So no data is lost
when one side finishes sending before the other.

### Ctrl+C

A `signal_set` waits for `SIGINT` and `SIGTERM`. On a signal it stops the
`io_context`, the paused coroutines are destroyed, and their sockets are
closed by their destructors.

## Exit codes

| Code | Meaning |
|---|---|
| 0 | Success |
| 1 | Error, such as connection refused, host not found or port in use |
| 105 | Invalid command-line arguments (from CLI11) |
| 130 | Interrupted by Ctrl+C or `SIGTERM` |

## Known limitations

- TCP only; no UDP yet.
- Listen mode accepts one client, then exits.
- Listen mode uses IPv4 on all interfaces (`0.0.0.0`), so other computers on
  your network may be able to connect while it runs.
- If the other side closes completely while you are typing in a terminal, `nc`
  notices only on your next line or two, when sending fails with
  `Broken pipe`.
- No timeouts: connecting to an unreachable host waits for the system's
  timeout.

## Project layout

```
include/nc/Cli.hpp          command-line options (CLI11)
include/nc/Options.hpp      parsed options
include/nc/Config.hpp       constants
include/nc/Connection.hpp   network coroutines
src/main.cpp                event loop, Ctrl+C, client and server sessions
src/Cli.cpp
src/Connection.cpp
```
