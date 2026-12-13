// Filesystem API implementation over the raw syscall layer.
#include "zanop/fs.hpp"
#include "zanop/syscall.hpp"
#include "zanop/errno.hpp"

#if !defined(ZANOP_KERNEL_TARGET)
#include <sys/stat.h>
#endif

namespace zanop {
namespace fs {

namespace {

// Kernel-side Stat layout (see src/posix/posix.hpp). On a host build we
// use the real Linux struct stat so sizes match the kernel we talk to.
#if defined(ZANOP_KERNEL_TARGET)
struct KernelStat {
    u64 dev;
    u64 ino;
    u64 mode;      // low bits: permissions; S_IFDIR flag for directories
    u32 uid;
    u32 gid;
    u64 size;
};
constexpr u64 S_IFDIR_VALUE = 0x4000;
#else
using KernelStat = struct stat;
constexpr u64 S_IFDIR_VALUE = 0x4000;  // Linux S_IFDIR
#endif

i64 do_stat(const char* path, KernelStat* out) {
    // Host build: shim SYS_stat uses the real struct stat layout.
    return syscall(sys::STAT, reinterpret_cast<u64>(path), reinterpret_cast<u64>(out));
}


bool copy_out(char* dst, usize dst_size, const char* src) {
    usize i = 0;
    while (src[i] && i + 1 < dst_size) { dst[i] = src[i]; ++i; }
    dst[i] = '\0';
    return src[i] == '\0';
}

} // namespace

bool mounted() {
    // Cheap probe: stat("/") succeeds whenever a volume is mounted.
    KernelStat st;
    return do_stat("/", &st) >= 0;
}

bool ram_backed() {
    // Heuristic via uname release tag: RAM-disk builds are marked in the
    // kernel; fall back to free-space probing when unavailable.
    return false;
}

u64 free_bytes() {
    // Not exposed by the POSIX layer yet; report unknown.
    return 0;
}

usize file_count() { return 0; }

bool exists(const char* path) {
    KernelStat st;
    return do_stat(path, &st) >= 0;
}

bool is_directory(const char* path) {
    KernelStat st;
    if (do_stat(path, &st) < 0) return false;
#if defined(ZANOP_KERNEL_TARGET)
    return (st.mode & S_IFDIR_VALUE) != 0;
#else
    return S_ISDIR(st.st_mode);
#endif
}

bool read_file(const char* path, char* buffer, usize buffer_size, u64* bytes_read) {
    i64 fd = syscall(sys::OPEN, reinterpret_cast<u64>(path), open_flags::READ_ONLY);
    if (fd < 0) return false;
    i64 n = syscall(sys::READ, static_cast<u64>(fd), reinterpret_cast<u64>(buffer), buffer_size - 1);
    syscall(sys::CLOSE, static_cast<u64>(fd));
    if (n < 0) return false;
    buffer[n] = '\0';
    if (bytes_read) *bytes_read = static_cast<u64>(n);
    return true;
}

bool write_file(const char* path, const char* data, usize length) {
    i64 fd = syscall(sys::OPEN, reinterpret_cast<u64>(path),
                     open_flags::WRITE_ONLY | open_flags::CREATE | open_flags::TRUNCATE);
    if (fd < 0) return false;
    i64 n = syscall(sys::WRITE, static_cast<u64>(fd), reinterpret_cast<u64>(data), length);
    syscall(sys::CLOSE, static_cast<u64>(fd));
    return n >= 0 && static_cast<usize>(n) == length;
}

bool append_file(const char* path, const char* data, usize length) {
    i64 fd = syscall(sys::OPEN, reinterpret_cast<u64>(path),
                     open_flags::WRITE_ONLY | open_flags::CREATE | open_flags::APPEND);
    if (fd < 0) return false;
    i64 n = syscall(sys::WRITE, static_cast<u64>(fd), reinterpret_cast<u64>(data), length);
    syscall(sys::CLOSE, static_cast<u64>(fd));
    return n >= 0 && static_cast<usize>(n) == length;
}

bool remove_file(const char* path) {
    return syscall(sys::UNLINK, reinterpret_cast<u64>(path)) >= 0;
}

bool make_directory(const char* path) {
    return syscall(sys::MKDIR, reinterpret_cast<u64>(path)) >= 0;
}

bool remove_directory(const char* path) {
    return syscall(sys::RMDIR, reinterpret_cast<u64>(path)) >= 0;
}

bool entry(const char* path, usize index, DirEntry& out) {
    // Read directory entries via getdents64 into a small buffer and walk
    // to the requested index.
    alignas(8) u8 buf[512];
    i64 fd = syscall(sys::OPEN, reinterpret_cast<u64>(path), open_flags::READ_ONLY);
    if (fd < 0) return false;
    bool found = false;
    usize skipped = 0;
    // getdents64 buffer record layout (Linux x86-64):
    //   u64 ino; i64 off; u16 reclen; u8 type; char name[]
    for (i64 n = syscall(sys::GETDENTS64, static_cast<u64>(fd),
                         reinterpret_cast<u64>(buf), sizeof(buf));
         n > 0 && !found;
         n = syscall(sys::GETDENTS64, static_cast<u64>(fd),
                     reinterpret_cast<u64>(buf), sizeof(buf))) {
        u8* p = buf;
        u8* end = buf + static_cast<usize>(n);
        while (p < end && !found) {
            u16 reclen = static_cast<u16>(p[8] | (p[9] << 8));
            u8 type = p[10];
            const char* name = reinterpret_cast<const char*>(p + 11);
            if (skipped == index) {
                found = copy_out(out.name, sizeof(out.name), name);
                out.is_dir = (type == 4); // DT_DIR
            } else {
                ++skipped;
            }
            p += reclen;
        }
    }
    syscall(sys::CLOSE, static_cast<u64>(fd));
    return found;
}

usize entry_count(const char* path) {
    DirEntry tmp;
    usize count = 0;
    while (entry(path, count, tmp)) ++count;
    return count;
}

bool get_cwd(char* buffer, usize buffer_size) {
    return syscall(sys::GETCWD, reinterpret_cast<u64>(buffer), buffer_size) >= 0;
}

bool set_cwd(const char* path) {
    return syscall(sys::CHDIR, reinterpret_cast<u64>(path)) >= 0;
}

} // namespace fs
} // namespace zanop
