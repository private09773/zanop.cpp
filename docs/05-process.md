# Guide 5 — Process and System Information

Header: `zanop/process.hpp`. Namespace: `zanop::process`.

These functions answer "who am I, where am I running" questions. Like
everywhere in the SDK they are bool-returning on the high level and
syscall-backed underneath.

## 5.1 Kernel identity — `uname`

```cpp
struct UtsName {
    char sysname[65];
    char nodename[65];
    char release[65];   // kernel version string
    char version[65];
    char machine[65];
};

bool uname(UtsName& out);
```

```cpp
zanop::UtsName uts{};
if (zanop::process::uname(uts)) {
    zanop::console::write("running on ");
    zanop::console::write_line(uts.release);
} else {
    zanop::console::write_line("host build - no kernel identity");
}
```

The bundled `zanop-demo` prints exactly this.

## 5.2 Process identity

```cpp
u32 pid();          // process id
u32 parent_pid();   // parent process id
u32 uid();          // user id
u32 gid();          // group id
void exit(int status);
bool kill(u32 pid, int signal);
bool wait(u32 pid, int* status);
bool exec(const char* path, const char* const* argv, const char* const* envp);
void yield();
u64  brk(u64 new_break);
```

Each returns the value directly (they are `u32`); `kill`, `wait` and
`exec` return `bool`:

```cpp
zanop::console::write("pid: ");
// small number formatting is up to you; most apps log it as text
```

## 5.3 Process control (kernel target)

These exist in the syscall layer and therefore on ZDOS; host builds
return `-ENOSYS` for them (see the shim, guide 8.3):

| Syscall                         | Purpose                   |
| ------------------------------- | ------------------------- |
| `sys::EXIT` / `sys::EXIT_GROUP` | end the process           |
| `sys::EXECVE`                   | replace the process image |
| `sys::WAIT4`                    | wait for a child          |
| `sys::KILL`                     | signal another process    |
| `sys::SCHED_YIELD`              | give up the CPU slice     |

Apps normally just `return code;` from `zanop_main`, which performs the
exit for you.

## 5.4 Time

```cpp
// sys::CLOCK_GETTIME - monotonic/realtime clocks via the raw syscall
```

There is deliberately no date formatting in the SDK; GUI apps that need
a clock draw digits from the tick value they read with the raw syscall
(guide 8).
