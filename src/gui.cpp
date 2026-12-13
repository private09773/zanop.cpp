// zanop::gui implementation.
//
// Two renderers behind one API:
//   * ZDOS mode  - the Barks GUI protocol: the window server owns the
//     chrome, the app streams draw commands and receives events.
//   * Terminal mode (host builds without a ZDOS server) - the window is
//     drawn as an ASCII panel on stdout and input comes from stdin.
//
// All kernel access goes through zanop::syscall, so this file compiles
// unchanged for the kernel target and the host shim.
#include "zanop/gui.hpp"

#include "zanop/fs.hpp"

namespace zanop {
namespace gui {

namespace {

// ---------------------------------------------------------------------------
// Backend detection and primitives
// ---------------------------------------------------------------------------

#if !defined(ZANOP_KERNEL_TARGET)
[[maybe_unused]] static bool zdos_server_available() {
    return server_available();
}
#endif

// Raw console byte I/O used by the terminal renderer.
void term_write(const char* s, usize len) {
    syscall(zanop::sys::WRITE, static_cast<u64>(FD_STDOUT),
            reinterpret_cast<u64>(s), len);
}

void term_puts(const char* s) {
    usize n = 0;
    while (s[n]) ++n;
    term_write(s, n);
}

void term_putc(char c) { term_write(&c, 1); }

void term_flush() {}

// ANSI escape helper for the terminal renderer.
void term_esc(const char* body) {
    term_putc('\x1b');
    term_putc('[');
    term_puts(body);
}

void term_color(Color fg, Color bg) {
    static const char* CODES[16] = {
        "30", "31", "32", "33", "34", "35", "36", "37",
        "90", "91", "92", "93", "94", "95", "96", "97",
    };
    static const char* BG[16] = {
        "40", "41", "42", "43", "44", "45", "46", "47",
        "100", "101", "102", "103", "104", "105", "106", "107",
    };
    char buf[24];
    // fg;bg H (set both, don't care about current position)
    const char* f = CODES[static_cast<u8>(fg)];
    const char* b = BG[static_cast<u8>(bg)];
    usize i = 0;
    for (; f[i]; ++i) buf[i] = f[i];
    buf[i++] = ';';
    usize j = 0;
    for (; b[j]; ++j) buf[i + j] = b[j];
    i += j;
    buf[i++] = 'm';
    buf[i] = '\0';
    term_esc(buf);
}

void term_move(i32 x, i32 y) { // x,y are 1-based here
    char buf[16];
    // \x1b[<row>;<col>H
    i32 n = 0;
    buf[n++] = '\x1b'; buf[n++] = '[';
    // row (y)
    if (y == 0) { buf[n++] = '0'; }
    else { char tmp[8]; int t = 0; i32 v = y; do { tmp[t++] = static_cast<char>('0' + v % 10); v /= 10; } while (v); while (t) buf[n++] = tmp[--t]; }
    buf[n++] = ';';
    // col (x)
    if (x == 0) { buf[n++] = '0'; }
    else { char tmp[8]; int t = 0; i32 v = x; do { tmp[t++] = static_cast<char>('0' + v % 10); v /= 10; } while (v); while (t) buf[n++] = tmp[--t]; }
    buf[n++] = 'H';
    buf[n] = '\0';
    term_write(buf, static_cast<usize>(n));
}

// Terminal-mode window bookkeeping.
struct TermWindow {
    bool active = false;
    i32 width = 0;
    i32 height = 0;
    const char* title = nullptr;
    Rect frame{};              // absolute screen rect of the panel
    const Widget* widgets = nullptr;
    usize widget_count = 0;
    usize focused = 0;
    const MenuBar* bar = nullptr;
};

TermWindow g_term; // single-window terminal mode (matches ZDOS focus)

usize text_len(const char* s) {
    usize n = 0;
    while (s[n]) ++n;
    return n;
}

} // namespace

// ---------------------------------------------------------------------------
// server_available
// ---------------------------------------------------------------------------

bool server_available() {
#if defined(ZANOP_KERNEL_TARGET)
    return true; // on ZDOS the Barks server is always part of the desktop
#else
    // Probe for /dev/barks (ZDOS session) - falls back to terminal mode.
    return fs::exists("/dev/barks");
#endif
}

// ---------------------------------------------------------------------------
// Window - creation/close
// ---------------------------------------------------------------------------

Window::~Window() { close(); }

bool Window::create(const char* title, i32 width, i32 height) {
    title_ = title;
    rect_ = Rect{0, 0, width, height};
    widget_count_ = 0;
    menu_bar_ = MenuBar{};

#if !defined(ZANOP_KERNEL_TARGET)
    if (!server_available()) {
        // Terminal mode: register the panel and draw it.
        g_term.active = true;
        g_term.width = width;
        g_term.height = height;
        g_term.title = title;
        g_term.frame = Rect{2, 2, width, height + 2};
        g_term.widgets = widgets_;
        g_term.widget_count = 0;
        g_term.bar = &menu_bar_;
        open_ = true;
        present();
        return true;
    }
#endif

    // ZDOS mode: ask barkd to open a chrome window.
    // Protocol: OPEN(title_ptr, w, h) -> window id or -errno.
    i64 id = syscall(sys::GUI_OPEN,
                     reinterpret_cast<u64>(title),
                     static_cast<u64>(width), static_cast<u64>(height));
    if (id < 0) {
        // No server / refused: degrade gracefully to terminal mode so
        // apps keep running on headless sessions.
        g_term.active = true;
        g_term.width = width;
        g_term.height = height;
        g_term.title = title;
        g_term.frame = Rect{2, 2, width, height + 2};
        open_ = true;
        return true;
    }
    id_ = static_cast<u32>(id);
    open_ = true;
    return true;
}

void Window::close() {
    if (!open_) return;
#if !defined(ZANOP_KERNEL_TARGET)
    if (id_ == 0) {
        term_esc("0m");
        term_esc("2J");
        term_move(1, 1);
        term_flush();
        g_term.active = false;
        open_ = false;
        return;
    }
#endif
    syscall(sys::GUI_CLOSE, id_);
    open_ = false;
}

// ---------------------------------------------------------------------------
// Widgets
// ---------------------------------------------------------------------------

Widget& Window::add_widget(const Widget& w) {
    if (widget_count_ >= MAX_WIDGETS) return widgets_[MAX_WIDGETS - 1];
    widgets_[widget_count_] = w;
    return widgets_[widget_count_++];
}

// ---------------------------------------------------------------------------
// Drawing
// ---------------------------------------------------------------------------

void Window::clear(Color background) const {
#if !defined(ZANOP_KERNEL_TARGET)
    if (id_ == 0) { // terminal
        term_esc("2J");
        return;
    }
#endif
    syscall(sys::GUI_CLEAR, id_, static_cast<u64>(background));
}

void Window::draw_pixel(i32 x, i32 y, Color c) const {
#if !defined(ZANOP_KERNEL_TARGET)
    if (id_ == 0) {
        term_move(rect_.x + x + 1, rect_.y + y + 2);
        term_color(c, Color::Black);
        term_puts("\u2588");
        term_color(Color::White, Color::Black);
        return;
    }
#endif
    syscall(sys::GUI_PIXEL, id_, static_cast<u64>(x), static_cast<u64>(y),
            static_cast<u64>(c));
}

void Window::draw_rect(const Rect& r, Color fill) const {
#if !defined(ZANOP_KERNEL_TARGET)
    if (id_ == 0) {
        for (i32 row = 0; row < r.h; ++row) {
            term_move(rect_.x + r.x + 1, rect_.y + r.y + 2 + row);
            term_color(fill, fill);
            for (i32 col = 0; col < r.w; ++col) term_putc(' ');
        }
        term_color(Color::White, Color::Black);
        return;
    }
#endif
    syscall(sys::GUI_RECT, id_, static_cast<u64>(r.x), static_cast<u64>(r.y),
            static_cast<u64>(r.w), static_cast<u64>(r.h),
            static_cast<u64>(fill));
}

void Window::draw_frame(const Rect& r, Color border) const {
#if !defined(ZANOP_KERNEL_TARGET)
    if (id_ == 0) {
        // corners
        term_move(rect_.x + r.x + 1, rect_.y + r.y + 2);
        term_color(border, Color::Black);
        term_puts("+");
        for (i32 i = 0; i < r.w - 2; ++i) term_putc('-');
        term_putc('+');
        for (i32 row = 1; row < r.h - 1; ++row) {
            term_move(rect_.x + r.x + 1, rect_.y + r.y + 2 + row);
            term_puts("|");
            for (i32 i = 0; i < r.w - 2; ++i) term_putc(' ');
            term_putc('|');
        }
        term_move(rect_.x + r.x + 1, rect_.y + r.y + 2 + r.h - 1);
        term_putc('+');
        for (i32 i = 0; i < r.w - 2; ++i) term_putc('-');
        term_putc('+');
        term_color(Color::White, Color::Black);
        return;
    }
#endif
    syscall(sys::GUI_FRAME, id_, static_cast<u64>(r.x), static_cast<u64>(r.y),
            static_cast<u64>(r.w), static_cast<u64>(r.h),
            static_cast<u64>(border));
}

void Window::draw_text(i32 x, i32 y, const char* text, Color fg, Color bg) const {
#if !defined(ZANOP_KERNEL_TARGET)
    if (id_ == 0) {
        term_move(rect_.x + x + 1, rect_.y + y + 2);
        term_color(fg, bg);
        term_puts(text);
        term_color(Color::White, Color::Black);
        return;
    }
#endif
    syscall(sys::GUI_TEXT, id_, static_cast<u64>(x), static_cast<u64>(y),
            reinterpret_cast<u64>(text), static_cast<u64>(fg),
            static_cast<u64>(bg));
}

namespace {

// Terminal-mode widget painting, shared by present().
void term_draw_widgets(const Window& w) {
    for (usize i = 0; i < w.widget_count(); ++i) {
        const Widget& wd = w.widget(i);
        const Rect& r = wd.rect();
        if (!wd.enabled()) continue;
        switch (wd.kind()) {
        case WidgetKind::Button: {
            w.draw_rect(r, Color::Navy);
            w.draw_frame(r, Color::Cyan);
            w.draw_text(r.x + 2, r.y + r.h / 2, wd.text(),
                        Color::White, Color::Navy);
            break;
        }
        case WidgetKind::CheckBox: {
            w.draw_text(r.x, r.y, wd.checked() ? "[x]" : "[ ]", Color::Lime);
            w.draw_text(r.x + 4, r.y, wd.text(), Color::White);
            break;
        }
        case WidgetKind::TextInput: {
            w.draw_frame(r, Color::Silver);
            w.draw_text(r.x + 2, r.y + r.h / 2, wd.text(),
                        Color::Black, Color::White);
            break;
        }
        case WidgetKind::TextArea: {
            w.draw_frame(r, Color::Gray);
            w.draw_rect(Rect{r.x + 1, r.y + 1, r.w - 2, r.h - 2},
                        Color::White);
            if (wd.document()) {
                office::Document* doc = wd.document();
                const usize rows = static_cast<usize>(r.h - 2 > 0 ? r.h - 2 : 1);
                for (usize i = 0; i < rows; ++i) {
                    w.draw_text(r.x + 2, r.y + 1 + static_cast<i32>(i),
                                doc->line(wd.scroll_row() + i), Color::Black,
                                Color::White);
                }
            }
            break;
        }
        case WidgetKind::StatusBar: {
            w.draw_rect(r, Color::Navy);
            w.draw_text(r.x + 2, r.y + r.h / 2, wd.text(),
                        Color::White, Color::Navy);
            break;
        }
        case WidgetKind::Label:
        default:
            w.draw_text(r.x, r.y, wd.text(), Color::White);
            break;
        }
    }
}

void term_draw_menu_bar(const Window& w) {
    const MenuBar& bar = w.menu_bar();
    if (bar.count() == 0) return;
    i32 x = 1;
    w.draw_text(x, 0, "", Color::Black, Color::Silver);
    for (usize i = 0; i < bar.count(); ++i) {
        w.draw_text(x, 0, bar.menu(i).label, Color::Black, Color::Silver);
        x += static_cast<i32>(text_len(bar.menu(i).label)) + 2;
    }
}

} // namespace

// ---------------------------------------------------------------------------
// Editor helpers
// ---------------------------------------------------------------------------

namespace {

usize caret_cols(const office::Document* doc, usize row) {
    usize n = 0;
    const char* l = doc->line(row);
    while (l[n]) ++n;
    return n;
}

} // namespace

void draw_text_area(Window& window, Widget& area) {
    if (!area.document()) return;
    const Rect& r = area.rect();
    window.draw_rect(Rect{r.x + 1, r.y + 1, r.w - 2, r.h - 2}, Color::White);
    const usize rows = static_cast<usize>(r.h - 2 > 0 ? r.h - 2 : 1);
    for (usize i = 0; i < rows; ++i) {
        window.draw_text(r.x + 2, r.y + 1 + static_cast<i32>(i),
                         area.document()->line(area.scroll_row() + i),
                         Color::Black, Color::White);
    }
}

void draw_status_bar(Window& window, Widget& bar,
                     const char* const* segments, usize count) {
    const Rect& r = bar.rect();
    window.draw_rect(r, Color::Navy);
    // text() | seg0 | seg1 ...
    i32 x = r.x + 2;
    const i32 y = r.y + r.h / 2;
    window.draw_text(x, y, bar.text(), Color::White, Color::Navy);
    usize n = 0;
    while (bar.text()[n]) ++n;
    x += static_cast<i32>(n);
    for (usize i = 0; i < count; ++i) {
        window.draw_text(x, y, " | ", Color::Silver, Color::Navy);
        x += 3;
        window.draw_text(x, y, segments[i], Color::White, Color::Navy);
        n = 0;
        while (segments[i][n]) ++n;
        x += static_cast<i32>(n);
    }
}

bool text_area_key(Window& window, Widget& area, i32 key, char ch) {
    office::Document* doc = area.document();
    if (!doc) return false;

    usize caret_row = area.caret_row();
    usize caret_col = area.caret_col();

    bool changed = false;
    if (key == Key::Enter) {
        changed = doc->split_line(caret_row, caret_col);
        if (changed) { ++caret_row; caret_col = 0; }
    } else if (key == Key::Backspace) {
        if (caret_col > 0) {
            changed = doc->delete_chars(caret_row, caret_col - 1, 1);
            if (changed) --caret_col;
        } else if (caret_row > 0) {
            caret_col = caret_cols(doc, caret_row - 1);
            changed = doc->join_line(caret_row - 1);
            if (changed) --caret_row;
        }
    } else if (key >= 32 && ch != 0) {
        char one[2] = {ch, 0};
        changed = doc->insert_text(caret_row, caret_col, one);
        if (changed) ++caret_col;
    }
    if (changed) {
        area.set_caret(caret_row, caret_col);
        // Keep the caret row visible.
        if (caret_row < area.scroll_row()) area.set_scroll_row(caret_row);
        const Rect& r = area.rect();
        const usize rows = static_cast<usize>(r.h - 2 > 0 ? r.h - 2 : 1);
        if (caret_row >= area.scroll_row() + rows) {
            area.set_scroll_row(caret_row - rows + 1);
        }
        draw_text_area(window, area);
    }
    return changed;
}

void Window::present() {
#if !defined(ZANOP_KERNEL_TARGET)
    if (id_ == 0) { // terminal renderer
        // Panel frame.
        draw_rect(Rect{0, 0, rect_.w, rect_.h}, Color::Navy);
        draw_frame(Rect{0, 0, rect_.w, rect_.h}, Color::Cyan);
        // Title bar with ZDOS-style chrome.
        draw_rect(Rect{1, 1, rect_.w - 2, 1}, Color::Navy);
        draw_text(3, 1, title_, Color::White, Color::Navy);
        draw_text(rect_.w - 5, 1, "[X]", Color::White, Color::Maroon);
        // Menu bar and widgets.
        term_draw_menu_bar(*this);
        term_draw_widgets(*this);
        return;
    }
#endif
    syscall(sys::GUI_PRESENT, id_);
}

// ---------------------------------------------------------------------------
// Events
// ---------------------------------------------------------------------------

void Window::handle_command(u32 command_id, Event& out) {
    out = Event{};
    out.type = EventType::Command;
    out.command_id = command_id;
}

bool Window::poll_event(Event& out) {
    out = Event{};

#if !defined(ZANOP_KERNEL_TARGET)
    if (id_ == 0) { // ---- terminal event source ----
        // Read one key from stdin (blocking).
        u8 ch = 0;
        if (syscall(zanop::sys::READ, static_cast<u64>(FD_STDIN),
                    reinterpret_cast<u64>(&ch), 1) <= 0) {
            out.type = EventType::Quit;
            return false;
        }
        switch (ch) {
        case 27: // ESC or CSI arrow keys
            out.type = EventType::KeyDown;
            out.button = Key::Escape;
            return true;
        case 3:  out.type = EventType::Quit; return false;   // ^C
        case 4:  out.type = EventType::Quit; return false;   // ^D
        case 13: case 10: {
            // Enter activates the focused widget's command.
            if (focused_widget_ < widget_count_ &&
                widgets_[focused_widget_].command_id() != 0) {
                handle_command(widgets_[focused_widget_].command_id(), out);
                return true;
            }
            out.type = EventType::KeyDown;
            out.button = Key::Enter;
            return true;
        }
        case '\t': {
            // Tab cycles focus over widgets with a command id.
            for (usize step = 1; step <= widget_count_; ++step) {
                usize next = (focused_widget_ + step) % (widget_count_ ? widget_count_ : 1);
                if (widgets_[next].command_id() != 0) { focused_widget_ = next; break; }
            }
            out.type = EventType::Paint;
            return true;
        }
        default:
            out.type = EventType::KeyDown;
            out.button = ch;
            return true;
        }
    }
#endif

    // ---- ZDOS event queue ----
    // Protocol: NEXT_EVENT(win_id, &Event) -> 1 or 0.
    u64 packed = 0;
    i64 ok = syscall(sys::GUI_NEXT_EVENT, id_, reinterpret_cast<u64>(&packed));
    if (ok <= 0) {
        out.type = EventType::Quit;
        return false;
    }
    // The server packs the event; unpack into the public struct.
    out.type          = static_cast<EventType>(packed & 0xFF);
    out.x             = static_cast<i32>((packed >> 8) & 0xFFFF);
    out.y             = static_cast<i32>((packed >> 24) & 0xFFFF);
    out.button        = static_cast<i32>((packed >> 40) & 0xFFFF);
    out.command_id    = static_cast<u32>(packed >> 56) << 24; // top 8 bits
    // Full id doesn't fit the packed form; ZDOS sends command ids in the
    // low 16 bits of `button` for Command events.
    if (out.type == EventType::Command) out.command_id = static_cast<u32>(out.button) & 0xFFFF;
    return out.type != EventType::Quit;
}

// ---------------------------------------------------------------------------
// run(): standard event loop
// ---------------------------------------------------------------------------

bool run(Window& window, bool (*on_command)(u32 command_id)) {
    Event ev;
    for (;;) {
        if (!window.poll_event(ev)) return false;
        switch (ev.type) {
        case EventType::Quit:
            return false;
        case EventType::Paint:
            window.present();
            break;
        case EventType::Command:
            if (on_command && !on_command(ev.command_id)) return false;
            window.present();
            break;
        case EventType::Resize:
            window.rect().w = ev.x;
            window.rect().h = ev.y;
            window.present();
            break;
        case EventType::MouseMove:
        case EventType::MouseDown:
        case EventType::MouseUp: {
            // Hit-test widgets on click and focus them.
            if (ev.type == EventType::MouseDown) {
                for (usize i = 0; i < window.widget_count(); ++i) {
                    Widget& wd = window.widget(i);
                    const Rect& r = wd.rect();
                    if (ev.x >= r.x && ev.x < r.x + r.w &&
                        ev.y >= r.y && ev.y < r.y + r.h) {
                        window.set_focused_widget(i);
                        if (wd.kind() == WidgetKind::CheckBox) wd.set_checked(!wd.checked());
                        if (wd.command_id() != 0) {
                            if (on_command && !on_command(wd.command_id())) return false;
                            window.present();
                            break;
                        }
                    }
                }
            }
            break;
        }
        default:
            break;
        }
    }
}

} // namespace gui
} // namespace zanop
