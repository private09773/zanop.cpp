# Guide 8 — Syscall Reference

Header: `zanop/syscall.hpp`. This is the layer every other module is
built on; you need it only when the high-level API lacks something.

## 8.1 The raw call

```cpp
i64 syscall(u64 number,
            u64 a1 = 0, u64 a2 = 0, u64 a3 = 0,
            u64 a4 = 0, u64 a5 = 0, u64 a6 = 0);
```

- Numbering is **Linux x86-64**.
- Results are **negative errno** on failure (`-errno`), `>= 0` on
  success — see guide 2.4.

## 8.2 File, memory and process numbers

These are the numbers the Zanop kernel implements:

| Constant             | #   | Syscall                   |
| -------------------- | --- | ------------------------- |
| `sys::READ`          | 0   | read(fd, buf, count)      |
| `sys::WRITE`         | 1   | write(fd, buf, count)     |
| `sys::OPEN`          | 2   | open(path, flags)         |
| `sys::CLOSE`         | 3   | close(fd)                 |
| `sys::STAT`          | 4   | stat(path, &Stat)         |
| `sys::FSTAT`         | 5   | fstat(fd, &Stat)          |
| `sys::LSEEK`         | 8   | lseek(fd, off, whence)    |
| `sys::MMAP`          | 9   | mmap(...)                 |
| `sys::MUNMAP`        | 11  | munmap(addr, len)         |
| `sys::BRK`           | 12  | brk(addr)                 |
| `sys::ACCESS`        | 21  | access(path, mode)        |
| `sys::SCHED_YIELD`   | 24  | sched_yield()             |
| `sys::GETPID`        | 39  | getpid()                  |
| `sys::EXIT`          | 60  | exit(code)                |
| `sys::WAIT4`         | 61  | wait4(...)                |
| `sys::EXECVE`        | 59  | execve(...)               |
| `sys::KILL`          | 62  | kill(pid, sig)            |
| `sys::UNAME`         | 63  | uname(&UtsName)           |
| `sys::GETCWD`        | 79  | getcwd(buf, size)         |
| `sys::CHDIR`         | 80  | chdir(path)               |
| `sys::RENAME`        | 82  | rename(old, new)          |
| `sys::MKDIR`         | 83  | mkdir(path, mode)         |
| `sys::RMDIR`         | 84  | rmdir(path)               |
| `sys::UNLINK`        | 87  | unlink(path)              |
| `sys::GETUID`        | 102 | getuid()                  |
| `sys::GETGID`        | 104 | getgid()                  |
| `sys::GETPPID`       | 110 | getppid()                 |
| `sys::GETDENTS64`    | 217 | getdents64(fd, buf, size) |
| `sys::CLOCK_GETTIME` | 228 | clock_gettime(clk, &ts)   |
| `sys::EXIT_GROUP`    | 231 | exit_group(code)          |

## 8.3 Open flags

```cpp
namespace open_flags {
    READ_ONLY = 0; WRITE_ONLY = 1; CREATE = 2; TRUNCATE = 4; APPEND = 8;
}
```

```cpp
i64 fd = zanop::syscall(zanop::sys::OPEN, (u64)"/data/x.txt",
                        zanop::open_flags::CREATE | zanop::open_flags::WRITE_ONLY);
```

## 8.4 The Barks GUI protocol numbers

The GUI toolkit talks to the `barkd` window server through syscall
numbers in the reserved GUI range. You normally never call these —
`zanop::gui` does — but they are part of the public ABI and documented
here for driver/debugging work:

| Constant              | #      | Protocol                                         |
| --------------------- | ------ | ------------------------------------------------ |
| `sys::GUI_OPEN`       | 0xF000 | `(title, w, h)` → window id, or `-errno`         |
| `sys::GUI_CLOSE`      | 0xF001 | `(win_id)`                                       |
| `sys::GUI_CLEAR`      | 0xF002 | `(win_id, color)`                                |
| `sys::GUI_PIXEL`      | 0xF003 | `(win_id, x, y, color)`                          |
| `sys::GUI_RECT`       | 0xF004 | `(win_id, x, y, w, h, color)`                    |
| `sys::GUI_FRAME`      | 0xF005 | `(win_id, x, y, w, h, color)`                    |
| `sys::GUI_TEXT`       | 0xF006 | `(win_id, x, y, text, fg, bg)`                   |
| `sys::GUI_PRESENT`    | 0xF007 | `(win_id)` — composite to screen                 |
| `sys::GUI_NEXT_EVENT` | 0xF008 | `(win_id, &packed)` → 1/0; event packed into u64 |
| `sys::GUI_MENU`       | 0xF009 | `(win_id, menu_index)` — open a dropdown         |

The window server owns the chrome (title bar, close box, resize
border); draw commands always target the client area. Event packing:
`type` in bits 0–7, `x` in 8–23, `y` in 24–39, `button` in 40–55, and
for Command events the command id in the low 16 bits of `button`.

## 8.5 How the host build maps calls

`src/host_shim.cpp` implements `Syscall_posix_invoke` on POSIX hosts:

- File/console/memory/identity syscalls map **1:1** to Linux (same
  numbers — Zanop's ABI is Linux x86-64).
- Kernel-internal calls (`EXECVE`, `WAIT4`) return `-ENOSYS` (-38).
- Unknown numbers return `-ENOSYS`.

That is why apps behave identically on host and device, except for
process spawning and — without a ZDOS session — the GUI, which falls
back to terminal rendering (guide 6).

## 8.6 Writing your own wrapper

```cpp
bool beep() {
    // hypothetical kernel service
    return zanop::syscall(0xF010) == 0;
}
```

Rules: check `< 0` for failure, keep wrappers in your app (not the SDK),
and prefer the high-level modules whenever they exist.
