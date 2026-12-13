# Guide 3 — Console I/O

Header: `zanop/app.hpp` (included by `zanop.hpp`).
Namespace: `zanop::console`.

The console functions work on the three standard file descriptors and
are available in **every** environment: on ZDOS they map to the console
service; on host builds they map to fds 0/1/2.

## 3.1 Writing

```cpp
i64 write(const char* text);        // raw text to stdout
i64 write_line(const char* text);   // text + '\n'
i64 write_err(const char* text);    // raw text to stderr
```

Example:

```cpp
zanop::console::write("count: ");
zanop::console::write_line("42");
zanop::console::write_err("something went wrong\n");
```

Each returns the number of bytes written, or a negative value on error
(see guide 2.4).

## 3.2 Reading a line

```cpp
i64 read_line(char* buffer, usize buffer_size);
```

Reads characters from stdin until a newline (or end of input), NUL-
terminates, and returns the number of characters stored (not counting
the NUL). The newline itself is **not** stored.

```cpp
char name[64];
zanop::console::write("Your name: ");
zanop::console::read_line(name, sizeof name);
zanop::console::write("Hello, ");
zanop::console::write_line(name);
```

Notes:

- `buffer_size` includes room for the NUL. Input longer than the buffer
  is truncated safely.
- Returns `-1` if `buffer_size == 0`.

## 3.3 A tiny interactive example

```cpp
#include <zanop.hpp>

int zanop_main(const zanop::AppArgs&) {
    char line[128];
    for (;;) {
        zanop::console::write("> ");
        if (zanop::console::read_line(line, sizeof line) <= 0) break;
        if (line[0] == 'q' && line[1] == 'u' && line[2] == 'i' && line[3] == 't') break;
        zanop::console::write("you said: ");
        zanop::console::write_line(line);
    }
    return 0;
}

ZANOP_APP("repl", "1.0", "Zanop Technologies")
```

(Compare strings with a plain loop or your own helper — the SDK keeps
its API surface minimal on purpose.)

## 3.4 Console vs GUI

The console is the right tool for tools, scripts and pipes. For
anything with buttons, menus or windows, use the GUI toolkit — that is
guide 6. The two mix fine: GUI apps still write log lines with
`console::write_err`.
