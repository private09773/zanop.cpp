// Filesystem API: files, directories and volume information, built on
// the Zanop POSIX layer.
#pragma once

#include "types.hpp"

namespace zanop {

struct Stat {
    bool is_dir;
    u64 size;
    u32 uid;
    u32 gid;
    u32 mode;
};

struct DirEntry {
    char name[NAME_LIMIT + 1];
    bool is_dir;
};

namespace fs {

// Volume state.
bool mounted();
bool ram_backed();     // true when the volume is an in-RAM disk
u64 free_bytes();
usize file_count();

// Files.
bool exists(const char* path);
bool is_directory(const char* path);
bool read_file(const char* path, char* buffer, usize buffer_size, u64* bytes_read);
bool write_file(const char* path, const char* data, usize length);
bool append_file(const char* path, const char* data, usize length);
bool remove_file(const char* path);

// Directories.
bool make_directory(const char* path);
bool remove_directory(const char* path);
// Iterate a directory: entry(index) fills `out` and returns true while
// entries remain.
bool entry(const char* path, usize index, DirEntry& out);
usize entry_count(const char* path);

// Working directory (must fit PATH_LIMIT).
bool get_cwd(char* buffer, usize buffer_size);
bool set_cwd(const char* path);

} // namespace fs
} // namespace zanop
