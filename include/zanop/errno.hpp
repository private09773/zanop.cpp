// Error numbers, matching the Linux x86-64 values the Zanop kernel's
// POSIX layer uses (-errno results).
#pragma once

#include "types.hpp"

namespace zanop {

namespace err {
constexpr int PERM = 1;
constexpr int NOENT = 2;
constexpr int SRCH = 3;
constexpr int INTR = 4;
constexpr int IO = 5;
constexpr int NOEXEC = 8;
constexpr int BADF = 9;
constexpr int AGAIN = 11;
constexpr int NOMEM = 12;
constexpr int ACCES = 13;
constexpr int FAULT = 14;
constexpr int BUSY = 16;
constexpr int EXIST = 17;
constexpr int NODEV = 19;
constexpr int NOTDIR = 20;
constexpr int ISDIR = 21;
constexpr int INVAL = 22;
constexpr int NOSPC = 28;
constexpr int ROFS = 30;
constexpr int NAMETOOLONG = 36;
constexpr int NOSYS = 38;
constexpr int NOTEMPTY = 39;
} // namespace err

// True when `result` (a raw syscall result) is an error (-errno).
inline bool is_error(i64 result) { return result < 0; }

// Short human-readable description of a Zanop errno value.
const char* strerror(int errno_value);

} // namespace zanop
