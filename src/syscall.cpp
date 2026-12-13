// Raw syscall entry point.
//
// Two build modes:
//   * ZANOP_KERNEL_TARGET - built against the kernel sources (in-tree
//     tests): calls Syscall::posix_invoke() directly.
//   * Host build / ring-3 target: links against the libc-shim
//     Syscall_posix_invoke in src/host_shim.cpp (or the kernel's SYSCALL
//     entry when compiled for Zanop OS itself).
// Linux x86-64 numbering, -errno results.
#include "zanop/syscall.hpp"

extern "C" long long Syscall_posix_invoke(unsigned long long, unsigned long long,
                                          unsigned long long, unsigned long long,
                                          unsigned long long, unsigned long long,
                                          unsigned long long);

namespace zanop {

i64 syscall(u64 number, u64 a1, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6) {
    return Syscall_posix_invoke(number, a1, a2, a3, a4, a5, a6);
}

} // namespace zanop
