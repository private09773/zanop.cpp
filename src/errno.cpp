#include "zanop/errno.hpp"

namespace zanop {

const char* strerror(int e) {
    switch (e) {
    case err::PERM: return "Operation not permitted";
    case err::NOENT: return "No such file or directory";
    case err::SRCH: return "No such process";
    case err::INTR: return "Interrupted system call";
    case err::IO: return "I/O error";
    case err::NOEXEC: return "Exec format error";
    case err::BADF: return "Bad file descriptor";
    case err::AGAIN: return "Resource temporarily unavailable";
    case err::NOMEM: return "Cannot allocate memory";
    case err::ACCES: return "Permission denied";
    case err::FAULT: return "Bad address";
    case err::BUSY: return "Device or resource busy";
    case err::EXIST: return "File exists";
    case err::NODEV: return "No such device";
    case err::NOTDIR: return "Not a directory";
    case err::ISDIR: return "Is a directory";
    case err::INVAL: return "Invalid argument";
    case err::NOSPC: return "No space left on device";
    case err::ROFS: return "Read-only file system";
    case err::NAMETOOLONG: return "File name too long";
    case err::NOSYS: return "Function not implemented";
    case err::NOTEMPTY: return "Directory not empty";
    default: return "Unknown error";
    }
}

} // namespace zanop
