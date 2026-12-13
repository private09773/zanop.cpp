// host_shim.cpp - POSIX-host stand-in for the Zanop syscall layer.
//
// On a real Zanop system apps use the ring-3 `syscall` instruction. On a
// host build we route the SDK's calls to Linux syscalls so the SDK (and
// apps built with it) can be developed and tested off-device.
//
// Zanop's ABI is Linux x86-64, so file/console/memory syscalls map 1:1;
// kernel-internal calls (execve/wait4) are stubbed to -NOSYS.
#include <cerrno>
#include <cstdint>

extern "C" long syscall(long number, ...); // libc wrapper

namespace {

constexpr long SYS_read = 0, SYS_write = 1, SYS_open = 2, SYS_close = 3;
constexpr long SYS_stat = 4, SYS_lseek = 8, SYS_mmap = 9, SYS_munmap = 11;
constexpr long SYS_brk = 12, SYS_getpid = 39, SYS_getuid = 102, SYS_getgid = 104;
constexpr long SYS_getppid = 110, SYS_getdents64 = 217, SYS_getcwd = 79, SYS_chdir = 80;
constexpr long SYS_mkdir = 83, SYS_rmdir = 84, SYS_unlink = 87, SYS_uname = 63;

// Zanop open_flags bits (kernel semantics, see zanop/syscall.hpp) ->
// Linux O_* bits. The Zanop kernel implements the Zanop bits natively;
// the host shim must translate.
long translate_open_flags(unsigned long long zflags) {
    long out = 0;
    if (zflags & 1) out |= 01 /*O_WRONLY*/;        // WRITE_ONLY
    if (zflags & 2) out |= 0100 /*O_CREAT*/;       // CREATE
    if (zflags & 4) out |= 01000 /*O_TRUNC*/;      // TRUNCATE
    if (zflags & 8) out |= 02000 /*O_APPEND*/;     // APPEND
    return out;
}

} // namespace

extern "C" long Syscall_posix_invoke(unsigned long long n,
                                     unsigned long long a1, unsigned long long a2,
                                     unsigned long long a3, unsigned long long a4,
                                     unsigned long long a5, unsigned long long a6) {
    (void)a4; (void)a5; (void)a6;
    switch (static_cast<long>(n)) {
    case 0: return syscall(SYS_read, (long)a1, (long)a2, (long)a3);                    // READ
    case 1: return syscall(SYS_write, (long)a1, (long)a2, (long)a3);                   // WRITE
    case 2: return syscall(SYS_open, (long)a1, translate_open_flags(a2), 0644);        // OPEN
    case 3: return syscall(SYS_close, (long)a1);                                       // CLOSE
    case 4: return syscall(SYS_stat, (long)a1, (long)a2);                              // STAT
    case 8: return syscall(SYS_lseek, (long)a1, (long)a2, (long)a3);                   // LSEEK
    case 9: return syscall(SYS_mmap, (long)a1, (long)a2, (long)a3);                    // MMAP
    case 11: return syscall(SYS_munmap, (long)a1, (long)a2);                           // MUNMAP
    case 12: return syscall(SYS_brk, (long)a1);                                        // BRK
    case 21: { errno = 0; return syscall(SYS_stat, (long)a1, (long)&errno) >= 0 ? 0 : -2; } // ACCESS
    case 24: return syscall(158 /* sched_yield */);                                    // SCHED_YIELD
    case 39: return syscall(SYS_getpid);                                               // GETPID
    case 59: case 61: return -38;                                                      // EXECVE/WAIT4 (kernel-only)
    case 62: return syscall(62 /* kill */, (long)a1, (long)a2);                        // KILL
    case 63: return syscall(SYS_uname, (long)a1);                                      // UNAME
    case 79: return syscall(SYS_getcwd, (long)a1, (long)a2);                           // GETCWD
    case 80: return syscall(SYS_chdir, (long)a1);                                      // CHDIR
    case 83: return syscall(SYS_mkdir, (long)a1, 0755);                                // MKDIR
    case 84: return syscall(SYS_rmdir, (long)a1);                                      // RMDIR
    case 87: return syscall(SYS_unlink, (long)a1);                                     // UNLINK
    case 102: return syscall(SYS_getuid);                                              // GETUID
    case 104: return syscall(SYS_getgid);                                              // GETGID
    case 110: return syscall(SYS_getppid);                                             // GETPPID
    case 217: return syscall(SYS_getdents64, (long)a1, (long)a2, (long)a3);            // GETDENTS64
    case 231: syscall(231 /* exit_group */, (long)a1); __builtin_unreachable();        // EXIT_GROUP
    default: return -38;                                                               // -NOSYS
    }
}
