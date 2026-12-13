# Guide 4 — Filesystem

Header: `zanop/fs.hpp`. Namespace: `zanop::fs`.

Everything here works on the Zanop POSIX layer: on ZDOS against the
kernel filesystem, on host builds against the real filesystem — same
API both ways.

## 4.1 Volume state

```cpp
bool mounted();        // is a volume mounted at all?
bool ram_backed();     // true when the volume is an in-RAM disk
u64   free_bytes();    // free space in bytes
usize file_count();    // number of files on the volume
```

```cpp
if (zanop::fs::mounted()) {
    zanop::console::write_line("volume is up");
}
```

## 4.2 Files

```cpp
bool exists(const char* path);
bool is_directory(const char* path);
bool read_file(const char* path, char* buffer, usize buffer_size, u64* bytes_read);
bool write_file(const char* path, const char* data, usize length);
bool append_file(const char* path, const char* data, usize length);
bool remove_file(const char* path);
```

Reading a whole small file:

```cpp
char buf[512];
u64 n = 0;
if (zanop::fs::read_file("/etc/motd", buf, sizeof buf, &n)) {
    buf[n] = '\0';               // treat as text if you know it is
    zanop::console::write(buf);
} else {
    zanop::console::write_err("cannot read /etc/motd\n");
}
```

Writing one:

```cpp
const char* msg = "saved by my app\n";
zanop::fs::write_file("/data/log.txt", msg, 16);
```

> Paths are bounded by `PATH_LIMIT` (48 bytes including the NUL) —
> guide 2.2.

## 4.3 Directories

```cpp
bool make_directory(const char* path);
bool remove_directory(const char* path);
```

## 4.4 Listing a directory

Directory iteration is index-based; no iterators, no allocation:

```cpp
struct DirEntry {
    char name[NAME_LIMIT + 1];
    bool is_dir;
};

bool  entry(const char* path, usize index, DirEntry& out);
usize entry_count(const char* path);
```

Loop while `entry()` returns true:

```cpp
zanop::DirEntry e;
for (zanop::usize i = 0; zanop::fs::entry("/data", i, e); ++i) {
    zanop::console::write(e.is_dir ? "d " : "  ");
    zanop::console::write_line(e.name);
}
```

This is exactly what the bundled `examples/lister.cpp` does.

## 4.5 Working directory

```cpp
bool get_cwd(char* buffer, usize buffer_size);
bool set_cwd(const char* path);
```

```cpp
char cwd[zanop::PATH_LIMIT];
if (zanop::fs::get_cwd(cwd, sizeof cwd)) {
    zanop::console::write_line(cwd);
}
```

## 4.6 File metadata (`Stat`)

```cpp
struct Stat {
    bool is_dir;
    u64  size;
    u32  uid, gid, mode;
};
```

`Stat` is what the raw `sys::STAT` / `sys::FSTAT` syscalls fill in
(guide 8); the GUI file dialogs and `fs::entry` use it internally.
