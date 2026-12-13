// Process API: identity, lifetime and memory.
#pragma once

#include "types.hpp"

namespace zanop {

struct UtsName {
    char sysname[64];
    char nodename[64];
    char release[64];
    char version[64];
    char machine[64];
};

// On a host build the SDK talks to a real Linux kernel, whose utsname
// fields are exactly these sizes; the struct above already matches.

namespace process {

u32 pid();
u32 parent_pid();
u32 uid();
u32 gid();

void exit(int status);

// Kill another process by PID (needs permission).
bool kill(u32 pid, int signal);

// Wait for a child; pid 0 waits for any. Returns false on error.
bool wait(u32 pid, int* status);

// Replace the current process image with an ELF64 executable.
bool exec(const char* path, const char* const* argv, const char* const* envp);

// Yield the CPU voluntarily.
void yield();

// Heap: grow/shrink the program break (like sbrk).
u64 brk(u64 new_break);

// Query kernel version strings.
bool uname(UtsName& out);

} // namespace process
} // namespace zanop
