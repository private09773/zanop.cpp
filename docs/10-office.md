# Guide 10 — Office Suite Apps (`zanop::office`)

Header: `zanop/office.hpp` (also in `zanop.hpp`).
Namespaces: `zanop::office` (document model) and the editor widgets in
`zanop::gui`.

This module gives Office-Suite-style apps — word processors, editors,
note apps — the pieces they need on top of the SDK: a fixed-capacity
document, Enter/Backspace editing primitives, search & replace,
clipboard, statistics and load/save through the `fs` API.

Like the rest of the SDK there is **no heap allocation and no STL** in
the public API.

## 10.1 The Document class

```cpp
class Document {
    void clear();
    usize line_count() const;
    const char* line(usize index) const;            // "" when out of range
    bool set_line(usize index, const char* text);
    bool insert_line(usize index, const char* text);
    bool remove_line(usize index);

    bool insert_text(usize line, usize col, const char* text);
    bool delete_chars(usize line, usize col, usize count);

    bool split_line(usize line, usize col);         // Enter key
    bool join_line(usize line);                     // Backspace at col 0

    i64   find(const char* needle, usize from_line = 0) const;
    usize replace_all(const char* needle, const char* replacement);

    usize char_count() const;                       // excluding newlines
    usize word_count() const;

    bool load(const char* path);                    // via zanop::fs
    bool save(const char* path) const;
};
```

Limits (constants in the header):

| Constant        | Value | Meaning                   |
| --------------- | ----- | ------------------------- |
| `DOC_MAX_LINES` | 256   | lines per document        |
| `DOC_LINE_MAX`  | 120   | chars per line, incl. NUL |
| `CLIP_MAX`      | 256   | clipboard size, incl. NUL |

All mutating functions return `bool`; `false` means the operation would
overflow a limit (document full, line too long) — check it and show a
message, exactly like a desktop office app refusing a paste that
doesn't fit.

## 10.2 Editing primitives

```cpp
Document d;
d.set_line(0, "abcdef");
d.split_line(0, 3);   // -> "abc" / "def"     (user pressed Enter)
d.join_line(0);       // -> "abcdef"           (Backspace at col 0)
d.insert_text(0, 1, "XY");  // "aXYbcdef"
d.delete_chars(0, 1, 2);    // "adef"
```

`find` returns the **line index** of the first hit at or after
`from_line`, or `-1`. `replace_all` replaces every occurrence on every
line and returns the hit count; it never rescans its own replacements
(replacing `"a"` with `"aa"` is safe).

## 10.3 Statistics and clipboard

```cpp
usize chars = d.char_count();   // "L/W/C" counters in a status bar
usize words = d.word_count();

office::set_clipboard("copied line");   // per-process clipboard
const char* clip = office::clipboard(); // "" when empty
```

`office::text_width(text)` gives the rendered width in the GUI's fixed
font (1 cell per character today).

## 10.4 Persistence

```cpp
if (!doc.load("/data/report.txt")) {
    gui-window message: "Cannot open document";
}
doc.save("/data/report.txt");   // one line per row, '\n'-terminated
```

Files are plain text, so documents interchange with any other ZDOS or
host editor.

## 10.5 The editor widgets

Two GUI widget kinds were added for office apps (guide 6 lists the
basics of all widgets):

- **`WidgetKind::TextArea`** — a multi-line editor bound to a
  `Document`:

  ```cpp
  Widget area{WidgetKind::TextArea, Rect{8, 52, 464, 228}, "", 0};
  area.set_document(&doc);      // borrowed pointer, must outlive it
  area.set_caret(row, col);     // caret the key helpers move
  area.set_scroll_row(first);   // first visible line
  ```

- **`WidgetKind::StatusBar`** — the bottom info strip; draw it with the
  helper below (left text plus `" | "`-separated segments).

Helpers (in `zanop::gui`):

```cpp
void draw_text_area(Window& w, Widget& area);
void draw_status_bar(Window& w, Widget& bar,
                     const char* const* segments, usize count);
bool text_area_key(Window& w, Widget& area, i32 key, char ch);
```

`text_area_key` implements typing: printable characters insert at the
caret, `Key::Enter` splits the line, `Key::Backspace` deletes backwards
and joins with the previous line at column 0. It keeps the caret visible
by scrolling and repaints the area. It returns `true` when the document
changed (so you can refresh word counts).

## 10.6 A complete Writer-style app

The bundled `examples/writer.cpp` is a working mini word processor:
toolbar buttons, File/Edit/Format menus, a TextArea bound to a
`Document`, a live L/W/C status bar, copy/paste and replace-all.
Skeleton:

```cpp
Document doc;
Window window;
Widget* area;  Widget* status;

int zanop_main(const zanop::AppArgs&) {
    window.create("ZDOS Writer", 480, 320);
    window.set_menu_bar(MenuBar{kMenus, 3});
    // toolbar buttons (guide 7.2) ...
    area = &window.add_widget(
        Widget{WidgetKind::TextArea, Rect{8, 52, 464, 228}, "", 0});
    area->set_document(&doc);
    status = &window.add_widget(
        Widget{WidgetKind::StatusBar, Rect{0, 304, 480, 16}, "Ready", 0});
    // event loop: KeyDown -> text_area_key, Command -> menu actions
}

bool on_command(u32 id) {
    switch (id) {
    case CMD_SAVE:   doc.save(path); break;
    case CMD_COPY:   office::set_clipboard(doc.line(area->caret_row())); break;
    case CMD_PASTE:  doc.insert_text(area->caret_row(),
                                     area->caret_col(), office::clipboard()); break;
    case CMD_QUIT:   return false;
    }
    return true;
}
```

## 10.7 Future direction

The `Span` and `Style` types (`Bold`, `Italic`, `Underline` runs over
`[start, start+len)` ranges) already exist in the header for rich-text
rendering; wiring them into `TextArea` drawing is the planned next
step. Tables and print layout would build on the same fixed-buffer
style.

## 10.8 Tests

`tests/test_office.cpp` exercises the whole model (editing, split/join,
find/replace, clipboard, insert/remove line, save+load round trip):

```sh
g++ -std=c++20 -Iinclude tests/test_office.cpp src/*.cpp -o test_office
./test_office        # prints OFFICE TESTS: ALL PASS
```
