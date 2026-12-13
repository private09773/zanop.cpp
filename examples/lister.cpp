// lister.cpp - shows the fs API: lists the entries of a directory.
#include <zanop.hpp>

int zanop_main(const zanop::AppArgs& args) {
    const char* dir = args.argc > 1 ? args.argv[1] : "/";
    if (!zanop::fs::is_directory(dir)) {
        zanop::console::write_err("not a directory\n");
        return 1;
    }
    zanop::DirEntry e;
    for (zanop::usize i = 0; zanop::fs::entry(dir, i, e); ++i) {
        zanop::console::write(e.is_dir ? "d " : "  ");
        zanop::console::write_line(e.name);
    }
    return 0;
}

ZANOP_APP("lister", "1.0", "Zanop Technologies")
