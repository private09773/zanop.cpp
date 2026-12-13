# Guide 9 — Appendix

## 9.1 Constants cheat sheet

| Constant                     | Value                                                                | Header    |
| ---------------------------- | -------------------------------------------------------------------- | --------- |
| `PATH_LIMIT`                 | 48                                                                   | types.hpp |
| `NAME_LIMIT`                 | 47                                                                   | types.hpp |
| `FD_STDIN / STDOUT / STDERR` | 0 / 1 / 2                                                            | types.hpp |
| Max widgets per window       | 32                                                                   | gui.hpp   |
| SDK version macros           | `ZANOP_SDK_VERSION_MAJOR/MINOR/PATCH`, `ZANOP_SDK_VERSION` ("0.1.0") | zanop.hpp |

## 9.2 The Barks 16-colour palette

Slot order is part of the ABI — themes remap the slots, never your
code. GUI: `zanop::gui::Color`.

| Slot | Name      | Typical use                   |
| ---- | --------- | ----------------------------- |
| 0    | `Black`   | text on light fills           |
| 1    | `Maroon`  | dark accent, close-box        |
| 2    | `Green`   | success text                  |
| 3    | `Olive`   | warnings                      |
| 4    | `Navy`    | title bars, window background |
| 5    | `Purple`  | accents                       |
| 6    | `Teal`    | accents                       |
| 7    | `Silver`  | default window/dialog fill    |
| 8    | `Gray`    | disabled elements             |
| 9    | `Red`     | errors                        |
| 10   | `Lime`    | checkboxes, success           |
| 11   | `Yellow`  | highlights                    |
| 12   | `Blue`    | selection                     |
| 13   | `Fuchsia` | accents                       |
| 14   | `Cyan`    | window frames                 |
| 15   | `White`   | text on dark fills            |

## 9.3 GUI special keys

`zanop::gui::Key`: `Enter` (10), `Escape` (27), `Backspace` (8),
`Tab` (9), and the synthetic codes `Up Down Left Right Home End
Delete` (0x100–0x106).

## 9.4 File map of the SDK

```
include/zanop.hpp          umbrella header - include this
include/zanop/types.hpp    types + limits
include/zanop/errno.hpp    errno numbers
include/zanop/syscall.hpp  raw syscall + numbers (incl. GUI 0xF000..)
include/zanop/fs.hpp       filesystem API
include/zanop/process.hpp  system/process info
include/zanop/app.hpp      ZANOP_APP + console
include/zanop/gui.hpp      ZDOS GUI toolkit
include/zanop/office.hpp   Office-suite document model
src/syscall.cpp            syscall entry point
src/host_shim.cpp          POSIX host shim (host builds only)
src/gui.cpp                GUI implementation: Barks + terminal renderers
src/office.cpp             Document model implementation
src/fs.cpp, src/process.cpp, src/console.cpp, src/errno.cpp
examples/hello.cpp         smallest app
examples/lister.cpp        fs listing
examples/gui_demo.cpp      GUI: menus, buttons, checkbox, text field
examples/writer.cpp        Office-suite: Writer mini word processor
tests/test_office.cpp      Document model functional tests
main.cpp                   zanop-demo self-check app
```

## 9.5 Common pitfalls

1. **Paths longer than 47 chars** are rejected by the kernel — check
   against `PATH_LIMIT` before building paths.
2. **Forgetting `present()`** — draw calls buffer; without present
   nothing appears.
3. **Non-static strings in menu arrays** — menu items are borrowed; a
   `const char*` to a destroyed buffer draws garbage. Use string
   literals.
4. **Drawing after close** — a `Window` closes in its destructor;
   don't outlive it (store by value in the scope that owns the UI).
5. **Reading `Event::command_id` for other event types** — it is only
   valid when `type == EventType::Command`.

## 9.6 Licences

- **SDK source** (everything in this repository): GNU GPLv3-or-later —
  see `COPYING`.
- **Documentation** (this `docs/` folder and the official wiki):
  CC BY-NC-SA 4.0 International.
- Official online docs: <https://wiki.zanop-technologies.cc.cd>

## 9.7 Versioning

The SDK follows semantic versioning (`0.1.0` today). GUI syscall
numbers in the `0xF000` range and the packed-event format are stable
ABI once ZDOS ships them; widget kinds and palette slots are stable
API. New widgets or renderers are added in minor releases.
