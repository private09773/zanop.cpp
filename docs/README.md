# Zanop.cpp SDK Documentation

Welcome to the official documentation of **Zanop.cpp**, the SDK library
for **Zanop OS**. These pages take you from writing your very first app
to building full GUI applications for **ZDOS (Zanop Desktop OS)** with
the Barks GUI toolkit.

All documentation in this folder is licensed **CC BY-NC-SA 4.0
International**, matching the official wiki at
<https://wiki.zanop-technologies.cc.cd>. The SDK itself is licensed
under the GNU GPLv3-or-later (see `COPYING`).

## The guides, in reading order

| #   | Guide                                              | What you learn                                         |
| --- | -------------------------------------------------- | ------------------------------------------------------ |
| 1   | [01-getting-started.md](01-getting-started.md)     | What the SDK is, how it is built, your first app       |
| 2   | [02-types-and-errors.md](02-types-and-errors.md)   | SDK types, path limits, error handling                 |
| 3   | [03-console.md](03-console.md)                     | Text input and output                                  |
| 4   | [04-filesystem.md](04-filesystem.md)               | Files, directories, volumes                            |
| 5   | [05-process.md](05-process.md)                     | System information, process identity                   |
| 6   | [06-gui.md](06-gui.md)                             | The ZDOS GUI toolkit: windows, buttons, menus, widgets |
| 7   | [07-gui-cookbook.md](07-gui-cookbook.md)           | Complete GUI recipes and patterns                      |
| 8   | [08-syscall-reference.md](08-syscall-reference.md) | The raw syscall layer and GUI protocol numbers         |
| 9   | [09-appendix.md](09-appendix.md)                   | Limit constants, colour table, licence notes           |
| 10  | [10-office.md](10-office.md)                       | Office-suite: Document model, editor widgets, Writer   |

## At a glance: the SDK modules

```
zanop.hpp
├── types.hpp     fixed-width types, path limits, fd constants
├── errno.hpp     error numbers shared with the kernel
├── syscall.hpp   raw syscall() + sys:: numbers (incl. the GUI protocol)
├── fs.hpp        files, directories, volume info
├── process.hpp   uname/pid/uid style system queries
├── app.hpp       ZANOP_APP entry point + console I/O
├── gui.hpp       ZDOS GUI: windows, buttons, menus, widgets, events
└── office.hpp    Office-suite: Document model, clipboard, editor glue
```

## The golden rule of a Zanop app

Every app defines exactly one `ZANOP_APP` macro and implements
`zanop_main`:

```cpp
#include <zanop.hpp>

int zanop_main(const zanop::AppArgs&) {
    zanop::console::write_line("Hello, ZDOS!");
    return 0;
}

ZANOP_APP("hello", "1.0", "Your Name")
```

Start with guide 1 and work downward; every guide builds on the ones
before it.
