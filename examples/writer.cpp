// writer.cpp - "Writer": a mini word processor for ZDOS built with the
// zanop::office document model and the zanop::gui editor widgets.
//
// Menus: File (New/Open/Save/Quit), Edit (Copy/Paste/Find&Replace),
// Format (stats in the status bar). Runs native Barks GUI on ZDOS and
// terminal rendering on host builds (type text, Enter for new lines,
// Ctrl+S-style via menus).
#include <zanop.hpp>
#include <zanop/office.hpp>

using namespace zanop;
using namespace zanop::gui;
using namespace zanop::office;

enum : u32 {
    CMD_NEW = 1, CMD_OPEN, CMD_SAVE, CMD_QUIT,
    CMD_COPY, CMD_PASTE, CMD_FINDREPLACE, CMD_BOLD,
    CMD_LINE_UP, CMD_LINE_DOWN,
};

namespace {

const MenuItem kFileItems[] = {
    {"New", CMD_NEW, "Ctrl+N"},
    {"Open", CMD_OPEN, "Ctrl+O"},
    {"Save", CMD_SAVE, "Ctrl+S"},
    {nullptr, 0, nullptr, true},
    {"Quit", CMD_QUIT, "Alt+F4"},
};
const MenuItem kEditItems[] = {
    {"Copy line", CMD_COPY, "Ctrl+C"},
    {"Paste", CMD_PASTE, "Ctrl+V"},
    {"Find & Replace...", CMD_FINDREPLACE, "Ctrl+H"},
};
const MenuItem kFmtItems[] = {
    {"Bold selection", CMD_BOLD, "Ctrl+B"},
};
const Menu kMenus[] = {
    {"File", kFileItems, 5},
    {"Edit", kEditItems, 3},
    {"Format", kFmtItems, 1},
};

Document doc;             // the text being edited
Window window;            // the Writer window
Widget* text_area = nullptr;
Widget* status = nullptr;
const char* current_path = "/data/untitled.txt";

void refresh() {
    draw_text_area(window, *text_area);
    // Status bar: line/word/char counts.
    static char seg[64];
    usize lines = doc.line_count();
    usize words = doc.word_count();
    usize chars = doc.char_count();
    // small itoa helpers
    char* p = seg;
    *p++ = 'L';
    p += 0;
    usize v = lines; char tmp[12]; int t = 0;
    do { tmp[t++] = static_cast<char>('0' + v % 10); v /= 10; } while (v);
    while (t) *p++ = tmp[--t];
    *p++ = ' '; *p++ = 'W';
    v = words; t = 0;
    do { tmp[t++] = static_cast<char>('0' + v % 10); v /= 10; } while (v);
    while (t) *p++ = tmp[--t];
    *p++ = ' '; *p++ = 'C';
    v = chars; t = 0;
    do { tmp[t++] = static_cast<char>('0' + v % 10); v /= 10; } while (v);
    while (t) *p++ = tmp[--t];
    *p = '\0';

    const char* segs[1] = { current_path };
    draw_status_bar(window, *status, segs, 1);
    window.present();
}

bool on_command(u32 id) {
    switch (id) {
    case CMD_NEW:
        doc.clear();
        current_path = "/data/untitled.txt";
        break;
    case CMD_OPEN:
        doc.load(current_path);
        break;
    case CMD_SAVE:
        doc.save(current_path);
        break;
    case CMD_COPY: {
        // Copy the caret line.
        set_clipboard(doc.line(text_area->caret_row()));
        break;
    }
    case CMD_PASTE:
        doc.insert_text(text_area->caret_row(), text_area->caret_col(),
                        clipboard());
        break;
    case CMD_FINDREPLACE: {
        // Simple built-in pair for the demo: "teh" -> "the".
        usize n = doc.replace_all("teh", "the");
        (void)n;
        break;
    }
    case CMD_BOLD:
        break; // styling lands with rich text runs in a later release
    case CMD_QUIT:
        return false;
    default:
        break;
    }
    refresh();
    return true;
}

} // namespace

int zanop_main(const zanop::AppArgs&) {
    window.create("ZDOS Writer", 480, 320);
    window.set_menu_bar(MenuBar{kMenus, 3});

    // Toolbar row.
    window.add_widget(Widget{WidgetKind::Button, Rect{  8, 24, 56, 22}, "New",  CMD_NEW});
    window.add_widget(Widget{WidgetKind::Button, Rect{ 70, 24, 56, 22}, "Open", CMD_OPEN});
    window.add_widget(Widget{WidgetKind::Button, Rect{132, 24, 56, 22}, "Save", CMD_SAVE});
    window.add_widget(Widget{WidgetKind::Button, Rect{194, 24, 56, 22}, "Copy", CMD_COPY});
    window.add_widget(Widget{WidgetKind::Button, Rect{256, 24, 56, 22}, "Paste",CMD_PASTE});

    // Editor area: rows 24..280.
    text_area = &window.add_widget(
        Widget{WidgetKind::TextArea, Rect{8, 52, 464, 228}, "", 0});
    text_area->set_document(&doc);

    // Status strip at the bottom.
    status = &window.add_widget(
        Widget{WidgetKind::StatusBar, Rect{0, 304, 480, 16},
               "Ready", 0});

    doc.set_line(0, "Welcome to ZDOS Writer - start typing!");
    window.clear(Color::Silver);
    refresh();

    // Standard loop: menus/buttons; typing reaches us through
    // gui::run's KeyDown pass-through is app-level, so we poll keys
    // ourselves after run() would block - instead use manual loop.
    Event ev;
    for (;;) {
        if (!window.poll_event(ev)) break;
        if (ev.type == EventType::Quit) break;
        if (ev.type == EventType::Command) {
            if (!on_command(ev.command_id)) break;
        } else if (ev.type == EventType::KeyDown) {
            if (ev.button == Key::Enter) {
                text_area_key(window, *text_area, Key::Enter, 0);
            } else if (ev.button == Key::Backspace) {
                text_area_key(window, *text_area, Key::Backspace, 0);
            } else if (ev.button == Key::Up) {
                if (text_area->caret_row() > 0) {
                    text_area->set_caret(text_area->caret_row() - 1,
                                         text_area->caret_col());
                }
            } else if (ev.button == Key::Down) {
                text_area->set_caret(text_area->caret_row() + 1,
                                     text_area->caret_col());
            } else if (ev.button >= 32 && ev.button < 127) {
                text_area_key(window, *text_area, ev.button,
                              static_cast<char>(ev.button));
            }
            refresh();
        }
    }
    return 0;
}

ZANOP_APP("writer", "1.0", "Zanop Technologies")
