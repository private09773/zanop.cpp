// Raw system-call interface.
//
// On Zanop OS these compile to the ring-3 `syscall` instruction; when the
// SDK is built against the kernel (in-tree tests) they go through
// Syscall::posix_invoke(). Linux x86-64 numbering, -errno results.
#pragma once

#include "types.hpp"

namespace zanop {

// Issue a raw POSIX-style syscall with up to 6 arguments.
i64 syscall(u64 number, u64 a1 = 0, u64 a2 = 0, u64 a3 = 0, u64 a4 = 0, u64 a5 = 0, u64 a6 = 0);

// Linux x86-64 syscall numbers implemented by the Zanop kernel.
namespace sys {
constexpr u64 READ = 0;
constexpr u64 WRITE = 1;
constexpr u64 OPEN = 2;
constexpr u64 CLOSE = 3;
constexpr u64 STAT = 4;
constexpr u64 FSTAT = 5;
constexpr u64 LSEEK = 8;
constexpr u64 MMAP = 9;
constexpr u64 MUNMAP = 11;
constexpr u64 BRK = 12;
constexpr u64 ACCESS = 21;
constexpr u64 SCHED_YIELD = 24;
constexpr u64 GETPID = 39;
constexpr u64 EXIT = 60;
constexpr u64 KILL = 62;
constexpr u64 UNAME = 63;
constexpr u64 GETCWD = 79;
constexpr u64 CHDIR = 80;
constexpr u64 RENAME = 82;
constexpr u64 MKDIR = 83;
constexpr u64 RMDIR = 84;
constexpr u64 UNLINK = 87;
constexpr u64 GETUID = 102;
constexpr u64 GETGID = 104;
constexpr u64 GETPPID = 110;
constexpr u64 GETDENTS64 = 217;
constexpr u64 CLOCK_GETTIME = 228;
constexpr u64 EXIT_GROUP = 231;
constexpr u64 WAIT4 = 61;
constexpr u64 EXECVE = 59;
} // namespace sys

// open() flags (kernel OpenFlags semantics).
namespace open_flags {
constexpr u64 READ_ONLY = 0;
constexpr u64 WRITE_ONLY = 1;
constexpr u64 CREATE = 2;
constexpr u64 TRUNCATE = 4;
constexpr u64 APPEND = 8;
} // namespace open_flags

} // namespace zanop
