// App framework: the high-level entry point and console helpers that a
// Zanop application is written against.
//
// A Zanop app defines ZANOP_APP(major, minor) and implements
// `int zanop_main(const zanop::AppArgs&)`. The SDK's crt0 glue (see
// src/app.cpp) turns the process entry into this call.
#pragma once

#include "types.hpp"

namespace zanop {

struct AppArgs {
    int argc;
    const char* const* argv;
};

struct AppInfo {
    const char* name;
    const char* version;
    const char* author;
};

// Console I/O over fds 0/1.
namespace console {

// Read up to buffer_size-1 bytes into buffer, NUL-terminates. Returns
// the number of bytes read, or -1 on error.
i64 read_line(char* buffer, usize buffer_size);
i64 write(const char* text);
i64 write_line(const char* text);
i64 write_err(const char* text);

} // namespace console

} // namespace zanop

// Declares the app metadata and forwards to the user's zanop_main.
#define ZANOP_APP(NAME, VERSION, AUTHOR)                                     \
    int zanop_main(const ::zanop::AppArgs&);                                 \
    int main(int argc, char** argv) {                                        \
        ::zanop::AppArgs args{argc, argv};                                   \
        (void)(NAME); (void)(VERSION); (void)(AUTHOR);                       \
        return zanop_main(args);                                             \
    }

int zanop_main(const zanop::AppArgs& args);
