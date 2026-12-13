// zanop::gui - the ZDOS (Barks GUI) toolkit of the Zanop SDK.
//
// This is the official GUI layer for Zanop Desktop OS. It speaks the
// Barks GUI protocol understood by the ZDOS window server ("barkd"):
// apps create windows, the server draws the chrome (title bar, close
// button, resize border), and the app draws into the client area and
// reacts to events.
//
// On a host build (no ZDOS server running) the GUI falls back to a
// terminal renderer so the same app code runs anywhere: windows become
// bordered text panels, buttons become [ label ] items and menus become
// numbered pick-lists. The API is identical in both environments.
//
// The toolkit is deliberately dependency-free: no STL containers are
// required by the public API (only <cstdint> via types.hpp), so it
// links into even the most minimal ZDOS apps.
#pragma once

#include "types.hpp"
#include "syscall.hpp"
#include "office.hpp"

namespace zanop {
namespace gui {

// Barks GUI window-server syscall numbers (ZDOS ring-3 protocol).
// These live in the 0xF000 vendor range reserved for GUI services.
namespace sys {
constexpr u64 GUI_OPEN = 0xF000;       // (title, w, h) -> window id
constexpr u64 GUI_CLOSE = 0xF001;      // (win_id)
constexpr u64 GUI_CLEAR = 0xF002;      // (win_id, color)
constexpr u64 GUI_PIXEL = 0xF003;      // (win_id, x, y, color)
constexpr u64 GUI_RECT = 0xF004;       // (win_id, x, y, w, h, color)
constexpr u64 GUI_FRAME = 0xF005;      // (win_id, x, y, w, h, color)
constexpr u64 GUI_TEXT = 0xF006;       // (win_id, x, y, text, fg, bg)
constexpr u64 GUI_PRESENT = 0xF007;    // (win_id)
constexpr u64 GUI_NEXT_EVENT = 0xF008; // (win_id, &packed) -> 1/0
constexpr u64 GUI_MENU = 0xF009;       // (win_id, menu_index) -> opens dropdown
} // namespace sys

// ---------------------------------------------------------------------------
// Geometry
// ---------------------------------------------------------------------------

struct Rect {
    i32 x = 0, y = 0, w = 0, h = 0;
};

struct Point {
    i32 x = 0, y = 0;
};

// Colour indices of the ZDOS 16-colour Barks palette. Apps should use
// these named slots (not raw values) so themes keep working.
enum class Color : u8 {
    Black = 0, Maroon, Green, Olive, Navy, Purple, Teal, Silver,
    Gray, Red, Lime, Yellow, Blue, Fuchsia, Cyan, White,
};

// ---------------------------------------------------------------------------
// Events
// ---------------------------------------------------------------------------

enum class EventType : u8 {
    None = 0,
    Quit,          // window close requested by the ZDOS chrome
    MouseMove,
    MouseDown,     // button: 1 = left, 2 = middle, 4 = right
    MouseUp,
    KeyDown,       // key = ASCII/UTF-8 codepoint, or a Key:: constant
    KeyUp,
    Resize,
    Command,       // a menu item or button with a command id was activated
    Paint,         // window needs a repaint (call Window::present())
};

struct Event {
    EventType type = EventType::None;
    i32 x = 0;        // mouse position / resize size
    i32 y = 0;
    i32 button = 0;   // mouse button mask or key code below
    u32 command_id = 0; // set for EventType::Command
};

// Special key codes reported in Event::button for KeyDown/KeyUp.
namespace Key {
constexpr i32 Enter = 10, Escape = 27, Backspace = 8, Tab = 9;
constexpr i32 Up = 0x100, Down = 0x101, Left = 0x102, Right = 0x103;
constexpr i32 Home = 0x104, End = 0x105, Delete = 0x106;
} // namespace Key

// ---------------------------------------------------------------------------
// Menu bar, menus and items
// ---------------------------------------------------------------------------

// A single entry inside a Menu. `label` and `shortcut` are borrowed
// strings (static storage or owned by the app); command_id is reported
// back to the app as an EventType::Command when the item is chosen.
struct MenuItem {
    const char* label;
    u32 command_id;
    const char* shortcut = nullptr; // e.g. "Ctrl+O" (display only on ZDOS)
    bool separator = false;         // if true the other fields are ignored
};

// A drop-down menu attached to the menu bar.
struct Menu {
    const char* label;
    const MenuItem* items;
    usize item_count;
};

// A complete menu bar. Menus live in app-owned arrays, exactly like the
// rest of the SDK (no dynamic allocation).
class MenuBar {
public:
    MenuBar() = default;
    MenuBar(const Menu* menus, usize count) : menus_(menus), count_(count) {}

    usize count() const { return count_; }
    const Menu& menu(usize index) const { return menus_[index]; }

private:
    const Menu* menus_ = nullptr;
    usize count_ = 0;
};

// ---------------------------------------------------------------------------
// Widgets
// ---------------------------------------------------------------------------

// Widget kinds. ZDOS renders each with the native Barks look; the
// terminal fallback draws them in brackets/ASCII.
enum class WidgetKind : u8 {
    Label = 0,
    Button,
    CheckBox,
    TextInput,
    TextArea,    // multi-line editor bound to an office::Document
    StatusBar,   // bottom info strip (segments drawn left to right)
};

class Widget {
public:
    Widget() = default;
    Widget(WidgetKind kind, const Rect& r, const char* text, u32 command_id = 0)
        : kind_(kind), rect_(r), text_(text), command_id_(command_id) {}

    WidgetKind kind() const { return kind_; }
    const Rect& rect() const { return rect_; }
    const char* text() const { return text_; }
    u32 command_id() const { return command_id_; }
    bool checked() const { return checked_; }
    bool enabled() const { return enabled_; }
    office::Document* document() const { return doc_; }
    usize scroll_row() const { return scroll_row_; }

    void set_text(const char* text) { text_ = text; }
    void set_checked(bool on) { checked_ = on; }
    void set_enabled(bool on) { enabled_ = on; }
    void set_rect(const Rect& r) { rect_ = r; }
    // TextArea: bind the document it renders and edits.
    void set_document(office::Document* doc) { doc_ = doc; }
    void set_scroll_row(usize row) { scroll_row_ = row; }
    usize caret_row() const { return caret_row_; }
    usize caret_col() const { return caret_col_; }
    void set_caret(usize row, usize col) { caret_row_ = row; caret_col_ = col; }

private:
    WidgetKind kind_ = WidgetKind::Label;
    Rect rect_{};
    const char* text_ = "";
    u32 command_id_ = 0;
    bool checked_ = false;
    bool enabled_ = true;
    office::Document* doc_ = nullptr; // TextArea payload (borrowed)
    usize scroll_row_ = 0;            // TextArea first visible line
    usize caret_row_ = 0;             // TextArea caret
    usize caret_col_ = 0;
};

// ---------------------------------------------------------------------------
// Window
// ---------------------------------------------------------------------------

class Window {
public:
    Window() = default;
    ~Window();

    // Non-copyable: a Window owns server resources.
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    // Open a window with ZDOS chrome. `title` is borrowed. Returns
    // false if the GUI server is unreachable.
    bool create(const char* title, i32 width, i32 height);
    void close();

    bool is_open() const { return open_; }
    const char* title() const { return title_; }
    Rect& rect() { return rect_; }
    u32 id() const { return id_; }
    usize focused_widget() const { return focused_widget_; }
    void set_focused_widget(usize index) { focused_widget_ = index; }

    // Widget management (fixed capacity, no allocation).
    Widget& add_widget(const Widget& w);
    usize widget_count() const { return widget_count_; }
    Widget& widget(usize index) { return widgets_[index]; }
    const Widget& widget(usize index) const { return widgets_[index]; }

    // Menu bar shown in the ZDOS title area.
    void set_menu_bar(const MenuBar& bar) { menu_bar_ = bar; }
    const MenuBar& menu_bar() const { return menu_bar_; }

    // --- Drawing (into the window's client area, coordinates are
    // relative to it) ---
    void clear(Color background) const;
    void draw_text(i32 x, i32 y, const char* text, Color fg, Color bg = Color::Silver) const;
    void draw_rect(const Rect& r, Color fill) const;
    void draw_frame(const Rect& r, Color border) const; // 1px raised frame
    void draw_pixel(i32 x, i32 y, Color c) const;

    // Push the drawn frame to the screen (EventType::Paint handler).
    void present();

    // --- Event handling ---
    // Wait for the next event (blocking). Returns false when the
    // window was closed and no more events will arrive.
    bool poll_event(Event& out);

    // Dispatch helpers used by poll_event internally; apps normally
    // never call these.
    void handle_command(u32 command_id, Event& out);

private:
    static constexpr usize MAX_WIDGETS = 32;

    u32 id_ = 0;
    bool open_ = false;
    const char* title_ = "";
    Rect rect_{};
    Widget widgets_[MAX_WIDGETS]{};
    usize widget_count_ = 0;
    MenuBar menu_bar_{};
    usize focused_widget_ = 0;
};

// ---------------------------------------------------------------------------
// Editor helpers (office-suite glue on top of widgets)
// ---------------------------------------------------------------------------

// Render a TextArea widget from its bound document, honouring
// scroll_row(). Call after editing, before present().
void draw_text_area(Window& window, Widget& area);

// Render a StatusBar: draws widget text() plus `segments` of extra
// text left-to-right, separated by " | ".
void draw_status_bar(Window& window, Widget& bar,
                     const char* const* segments, usize count);

// Insert one character into the focused TextArea at the caret,
// handling Enter (split) and Backspace (delete/join). Returns true if
// the document changed.
bool text_area_key(Window& window, Widget& area, i32 key, char ch);

// ---------------------------------------------------------------------------
// Application-level helpers
// ---------------------------------------------------------------------------

// True when a ZDOS (Barks GUI) window server is available. When false
// the toolkit still works in terminal mode.
bool server_available();

// Run the standard event loop for a window until it is closed. Widgets
// with a command_id report EventType::Command; on_menu receives menu
// command ids first and may return false to close the window.
bool run(Window& window, bool (*on_command)(u32 command_id));

} // namespace gui
} // namespace zanop
