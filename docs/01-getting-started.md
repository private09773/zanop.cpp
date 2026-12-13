# Guide 1 — Getting Started

## 1.1 What Zanop.cpp is

Zanop.cpp is the official SDK for building applications that run on
**Zanop Desktop OS (ZDOS)** and future variants of Zanop OS. It wraps
the Zanop kernel's POSIX-style syscall layer in a small, dependency-free
C++20 library:

- **No libc dependency in the API surface.** Everything goes through
  `zanop::syscall()`, which the kernel (or the host shim, see 1.4)
  services.
- **Two build targets** from one source tree — see section 1.4.
- **GUI included.** The `zanop::gui` module speaks the Barks GUI
  protocol of ZDOS directly; no external toolkit needed.

> Distribution note (from the project README): the GUI layer targets the
> official ZDOS distributions based on Barks GUI. For custom
> distributions with their own GUI, use the SDK's console/TUI features,
> which are portable everywhere.

## 1.2 What you need

- A C++20 compiler (the SDK is tested with GCC 10+, Clang 12+)
- CMake 3.16 or later (optional — you can also compile by hand)
- On a real ZDOS system: nothing else; the kernel provides everything

## 1.3 Building the SDK

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

This produces:

- `libzanop.a` — the SDK static library
- `zanop-demo` — the self-check/demo app built from `main.cpp`
- `hello`, `lister`, `gui_demo` — example apps
  (built because `ZANOP_BUILD_EXAMPLES` defaults to `ON`)

To install for use in other projects:

```sh
cmake --install build
```

Other projects then use `find_package(Zanop)` and link `Zanop::zanop`.

## 1.4 Build modes

The SDK compiles in two modes; your app code does not change between
them.

| Mode                     | Configure with             | Syscalls go to                                        | GUI mode                                        |
| ------------------------ | -------------------------- | ----------------------------------------------------- | ----------------------------------------------- |
| **Host build** (default) | nothing special            | Linux syscalls via `src/host_shim.cpp`                | Terminal renderer (windows become ASCII panels) |
| **Kernel target**        | `-DZANOP_KERNEL_TARGET=ON` | `Syscall::posix_invoke()` in the Zanop kernel sources | Native Barks GUI via ring-3 syscalls            |

Kernel-target builds expect the kernel sources in a sibling
`zanop-kernel/` folder.

On the real ZDOS device, apps are compiled the same way as the kernel
target: syscalls become the ring-3 `syscall` instruction and GUI calls
talk to the `barkd` window server.

## 1.5 Your first app

Create `hello.cpp`:

```cpp
#include <zanop.hpp>

int zanop_main(const zanop::AppArgs&) {
    zanop::console::write_line("Hello from a Zanop SDK app!");
    return 0;
}

ZANOP_APP("hello", "1.0", "Zanop Technologies")
```

Compile and link against the SDK:

```sh
g++ -std=c++20 -Iinclude hello.cpp -Lbuild -lzanop -o hello
```

Run it:

```sh
./hello
Hello from a Zanop SDK app!
```

## 1.6 Anatomy of an app

- `ZANOP_APP(NAME, VERSION, AUTHOR)` declares the app metadata and
  generates the `main()` that forwards into your code. An app has
  exactly one of these.
- `zanop_main(const zanop::AppArgs&)` is your entry point.
  `AppArgs` carries `argc` and `argv`, exactly like C `main`.

```cpp
int zanop_main(const zanop::AppArgs& args) {
    if (args.argc > 1) {
        zanop::console::write("first argument: ");
        zanop::console::write_line(args.argv[1]);
    }
    return 0;   // process exit code
}
```

## 1.7 Where to go next

- Guide 2 explains the types and error conventions used everywhere.
- Guide 3 covers console I/O in full.
- Guides 4–5 cover the filesystem and process APIs.
- Guides 6–7 cover the ZDOS GUI toolkit — windows, buttons, menus.
