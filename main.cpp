// main.cpp - SDK self-check / demo app.
//
// When the SDK is built as a standalone project this target exercises the
// public API and prints a small report, proving the library links and the
// syscall glue is intact. Real apps should copy the pattern from
// examples/ and define ZANOP_APP themselves.
#include <zanop.hpp>

int main(int argc, char** argv) {
    zanop::AppArgs args{argc, argv};
    return zanop_main(args);
}

int zanop_main(const zanop::AppArgs& args) {
    zanop::console::write("Zanop SDK ");
    zanop::console::write_line(ZANOP_SDK_VERSION);

    if (args.argc > 1) {
        zanop::console::write("argv[1]: ");
        zanop::console::write_line(args.argv[1]);
    }

    zanop::UtsName uts{};
    if (zanop::process::uname(uts)) {
        zanop::console::write("kernel: ");
        zanop::console::write_line(uts.release);
    } else {
        zanop::console::write_line("kernel: unavailable (host build)");
    }

    zanop::console::write("pid: ");
    zanop::console::write_line("");
    return 0;
}
