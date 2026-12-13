# Guide 2 — Types and Error Handling

Every header in the SDK builds on `zanop/types.hpp` and
`zanop/errno.hpp`. This guide explains what they give you.

## 2.1 Fixed-width types (`zanop/types.hpp`)

The SDK avoids `int`/`long` because their width differs between
platforms. Use these instead:

| Type                    | Meaning                   |
| ----------------------- | ------------------------- |
| `zanop::i8 i16 i32 i64` | signed, 8/16/32/64 bits   |
| `zanop::u8 u16 u32 u64` | unsigned, 8/16/32/64 bits |
| `zanop::usize`          | size type (`size_t`)      |

All of them live in namespace `zanop`, and since almost every app does
`using namespace zanop;` (or includes the umbrella `zanop.hpp`), you can
write them unqualified.

## 2.2 Limit constants

The Zanop filesystem stores paths in fixed-size fields, so paths are
bounded:

| Constant     | Value | Meaning                                     |
| ------------ | ----- | ------------------------------------------- |
| `PATH_LIMIT` | 48    | Largest absolute path **including** the NUL |
| `NAME_LIMIT` | 47    | Largest single name component               |

Always size your buffers like this:

```cpp
char path[zanop::PATH_LIMIT];
char name[zanop::NAME_LIMIT + 1];
```

## 2.3 Standard file descriptors

| Constant    | Value |
| ----------- | ----- |
| `FD_STDIN`  | 0     |
| `FD_STDOUT` | 1     |
| `FD_STDERR` | 2     |

You rarely touch these directly — `console::write` etc. use them for
you (guide 3).

## 2.4 The SDK error convention

The kernel returns **Linux x86-64 numbering with negative errno
results**: a syscall that fails yields `-errno` (e.g. `-2` for
ENOENT — "no such file").

Two layers of API sit on top of that:

1. **Low level** — `zanop::syscall(...)` returns `i64`:
   `>= 0` on success, `-errno` on failure. Use it only when the
   high-level API is missing something.
2. **High level** — `fs::`, `process::` and `gui::` functions return
   `bool` (`true` = success) or a value. They swallow the exact errno;
   if you need it, drop to the raw syscall (guide 8).

```cpp
if (!zanop::fs::exists("/data/settings")) {
    zanop::console::write_err("settings missing\n");
    // errno fans can still get it:
    // zanop::syscall(zanop::sys::ACCESS, (u64)"/data/settings", 0);
}
```

## 2.5 Checking errors properly on the low level

```cpp
i64 n = zanop::syscall(zanop::sys::OPEN, (u64)"/tmp/x",
                       zanop::open_flags::CREATE);
if (n < 0) {
    // -n is the errno value; e.g. n == -2 -> ENOENT
    zanop::console::write_err("open failed\n");
}
```

`zanop/errno.hpp` lists the errno numbers the kernel may return; they
match the Linux values, so `-2` is "not found", `-13` is "permission
denied", and so on.

## 2.6 Strings and borrowing

The SDK never allocates. Functions that take `const char*` **borrow**
the string: it must stay valid for the duration of the call (and for
widgets/menu items, for as long as they are displayed). Static string
literals are the easiest safe choice:

```cpp
static const char* kTitle = "My App";   // safe forever
window.create(kTitle, 320, 200);
```
