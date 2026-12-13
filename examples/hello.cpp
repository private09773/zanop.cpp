// hello.cpp - the smallest Zanop app.
//
// Build the SDK first, then:
//   g++ -std=c++20 -I../include hello.cpp -L../build -lzanop -o hello
#include <zanop.hpp>

int zanop_main(const zanop::AppArgs&) {
    zanop::console::write_line("Hello from a Zanop SDK app!");
    return 0;
}

ZANOP_APP("hello", "1.0", "Zanop Technologies")
