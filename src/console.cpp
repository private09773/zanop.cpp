// Console helpers over fds 0/1/2.
#include "zanop/app.hpp"
#include "zanop/syscall.hpp"

namespace zanop {
namespace console {

i64 write(const char* text) {
    u64 n = 0;
    while (text[n]) ++n;
    return syscall(sys::WRITE, static_cast<u64>(FD_STDOUT), reinterpret_cast<u64>(text), n);
}

i64 write_line(const char* text) {
    i64 r = write(text);
    if (r >= 0) r = syscall(sys::WRITE, static_cast<u64>(FD_STDOUT), reinterpret_cast<u64>("\n"), 1);
    return r;
}

i64 write_err(const char* text) {
    u64 n = 0;
    while (text[n]) ++n;
    return syscall(sys::WRITE, static_cast<u64>(FD_STDERR), reinterpret_cast<u64>(text), n);
}

i64 read_line(char* buffer, usize buffer_size) {
    if (buffer_size == 0) return -1;
    usize filled = 0;
    while (filled + 1 < buffer_size) {
        char c;
        i64 n = syscall(sys::READ, static_cast<u64>(FD_STDIN), reinterpret_cast<u64>(&c), 1);
        if (n <= 0) break;
        if (c == '\n' || c == '\r') break;
        buffer[filled++] = c;
    }
    buffer[filled] = '\0';
    return static_cast<i64>(filled);
}

} // namespace console
} // namespace zanop
