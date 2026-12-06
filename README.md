# Tantalum

Tantalum is a small, low-level C library that wraps common POSIX socket
operations and helps turn numeric IPv4 and IPv6 addresses into socket address
structures. It aims to make these fundamentals easier to use while keeping the
underlying operating-system socket model visible.

## Platform support

Tantalum is **not cross-platform yet**. The current implementation uses POSIX
socket APIs and headers (including `sys/socket.h`, `unistd.h`, and
`netinet/in.h`), and the supplied Makefile assumes a Unix-like build
environment. In particular, it does not currently provide the Winsock setup,
types, or API adaptation required to build natively on Windows.

Broader cross-platform support is a planned direction, not a capability of the
current release. Until a portability layer and platform-specific builds and
tests are in place, treat POSIX-compatible systems as the supported target.

## Build and Test

Requires a POSIX-compatible environment, a C11 compiler, and `make`.

```sh
make
make test
```

The bind/listen tests use local port `8080`, which must be available.

Clean generated files:

```sh
make clean
```
