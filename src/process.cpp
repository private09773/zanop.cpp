// Process API implementation over the raw syscall layer.
#include "zanop/process.hpp"
#include "zanop/syscall.hpp"

namespace zanop {
namespace process {

namespace {
void copy_str(char* dst, usize n, const char* src) {
    usize i = 0;
    while (src[i] && i + 1 < n) { dst[i] = src[i]; ++i; }
    dst[i] = '\0';
}
} // namespace

u32 pid() {
    return static_cast<u32>(syscall(sys::GETPID));
}

u32 parent_pid() {
    return static_cast<u32>(syscall(sys::GETPPID));
}

u32 uid() { return static_cast<u32>(syscall(sys::GETUID)); }
u32 gid() { return static_cast<u32>(syscall(sys::GETGID)); }

void exit(int status) {
    syscall(sys::EXIT_GROUP, static_cast<u64>(status));
    __builtin_unreachable();
}

bool kill(u32 pid, int signal) {
    return syscall(sys::KILL, pid, static_cast<u64>(signal)) >= 0;
}

bool wait(u32 pid, int* status) {
    // wait4(pid=0 -> any child, options=0). rusage pointer omitted.
    return syscall(sys::WAIT4, pid, reinterpret_cast<u64>(status), 0) >= 0;
}

bool exec(const char* path, const char* const* argv, const char* const* envp) {
    return syscall(sys::EXECVE, reinterpret_cast<u64>(path),
                   reinterpret_cast<u64>(argv), reinterpret_cast<u64>(envp)) >= 0;
}

void yield() { syscall(sys::SCHED_YIELD); }

u64 brk(u64 new_break) {
    i64 r = syscall(sys::BRK, new_break);
    return r < 0 ? 0 : static_cast<u64>(r);
}

bool uname(UtsName& out) {
#if defined(ZANOP_KERNEL_TARGET)
    return syscall(sys::UNAME, reinterpret_cast<u64>(&out)) >= 0;
#else
    // Host build: the real Linux utsname is larger than UtsName, so
    // zero a full utsname-sized buffer and copy the strings out.
    struct HostUts {
        char sysname[65]; char nodename[65]; char release[65];
        char version[65]; char machine[65]; char domain[65];
    } h{};
    if (syscall(sys::UNAME, reinterpret_cast<u64>(&h)) < 0) return false;
    copy_str(out.sysname, sizeof(out.sysname), h.sysname);
    copy_str(out.nodename, sizeof(out.nodename), h.nodename);
    copy_str(out.release, sizeof(out.release), h.release);
    copy_str(out.version, sizeof(out.version), h.version);
    copy_str(out.machine, sizeof(out.machine), h.machine);
    return true;
#endif
}

} // namespace process
} // namespace zanop
