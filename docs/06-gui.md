# Guide 6 — The ZDOS GUI Toolkit

Header: `zanop/gui.hpp`. Namespace: `zanop::gui`.

This is the official GUI layer for **Zanop Desktop OS**. It speaks the
**Barks GUI protocol** of the ZDOS window server (`barkd`): you create
windows, the server draws the chrome (title bar, close box, resize
border), and your app draws into the client area and reacts to events.

**One API, two environments.** The exact same code runs:

- **natively on ZDOS** — real Barks windows on screen, and
- **on a host build / headless session** — a terminal renderer where
  windows become bordered ASCII panels, buttons become framed items,
  and keyboard events replace mouse events.

The toolkit detects which mode is available automatically (`gui::
server_available()` tells you which one you got).

## 6.1 A complete first GUI app

```cpp
#include <zanop.hpp>
using namespace zanop;
using namespace zanop::gui;

Window window;

// Command ids: every button/menu item carries one; the event loop
// reports it back to you.
enum : u32 { CMD_HELLO = 1, CMD_QUIT };

bool on_command(u32 id) {
    switch (id) {
    case CMD_HELLO:
        window.draw_text(12, 64, "Hello from ZDOS!", Color::Navy);
        window.present();
        break;
    case CMD_QUIT:
        return false;           // returning false closes the window
    }
    return true;
}

int zanop_main(const zanop::AppArgs&) {
    window.create("My first ZDOS app", 320, 200);
    window.add_widget(Widget{WidgetKind::Button, Rect{12, 40, 80, 24},
                             "Hello", CMD_HELLO});
    window.add_widget(Widget{WidgetKind::Button, Rect{100, 40, 80, 24},
                             "Quit", CMD_QUIT});
    window.clear(Color::Silver);
    window.present();

    gui::run(window, on_command);   // standard event loop
    return 0;
}

ZANOP_APP("first-gui", "1.0", "You")
```

## 6.2 Windows

```cpp
bool create(const char* title, i32 width, i32 height);  // borrowed title
void close();
bool is_open() const;
Rect& rect();           // client-area geometry, updated on resize
u32   id();             // barkd window id (0 in terminal mode)
```

`create()` never fails hard: if the Barks server is unreachable the
window transparently becomes a terminal panel, so GUI apps also run
over SSH and in pipes.

## 6.3 Widgets

Widgets live in a fixed array inside the window (up to 32, no heap):

```cpp
enum class WidgetKind : u8 { Label, Button, CheckBox, TextInput };

Widget(WidgetKind kind, const Rect& r, const char* text, u32 command_id = 0);

Widget& add_widget(const Widget& w);
Widget& widget(usize index);
usize   widget_count();
```

| Kind        | Renders as (ZDOS)   | Renders as (terminal) | Notes                                                            |
| ----------- | ------------------- | --------------------- | ---------------------------------------------------------------- |
| `Label`     | static text         | static text           | never activated                                                  |
| `Button`    | raised Barks button | framed `[ label ]`    | fires `command_id` on click/Enter                                |
| `CheckBox`  | Barks checkbox      | `[x]` / `[ ]` + text  | toggles on click; fires id if set                                |
| `TextInput` | Barks edit field    | white inset panel     | text is what you set; full editing is app-driven in this release |

Widget setters: `set_text`, `set_checked`, `set_enabled`, `set_rect`.
Disabled widgets are skipped when drawing and cannot be activated.

**Command id 0** means "no command" — such widgets are never reported
as `EventType::Command` (labels use this).

## 6.4 Buttons and command ids

A button does nothing by itself. You give it a command id, and when the
user clicks it (ZDOS: mouse; terminal: Tab-focus + Enter) the event
loop delivers an `EventType::Command` with that id to your callback.

Best practice: one `enum : u32 { ... }` of ids per app (as in 6.1), so
menus and buttons can share handlers.

## 6.5 Menus

Menus are data, not objects — plain arrays, no allocation:

```cpp
struct MenuItem {
    const char* label;
    u32 command_id;
    const char* shortcut;   // e.g. "Ctrl+O", display-only
    bool separator;         // draws a rule, ignores other fields
};

struct Menu {
    const char* label;      // shown in the menu bar
    const MenuItem* items;
    usize item_count;
};
```

Attach a bar to the window before the first `present()`:

```cpp
static const MenuItem kFileItems[] = {
    {"New",  CMD_NEW, "Ctrl+N"},
    {nullptr, 0, nullptr, true},        // separator
    {"Quit", CMD_QUIT, "Alt+F4"},
};
static const MenuItem kHelpItems[] = {
    {"About", CMD_ABOUT},
};
static const Menu kMenus[] = {
    {"File", kFileItems, 3},
    {"Help", kHelpItems, 1},
};

window.set_menu_bar(MenuBar{kMenus, 2});
```

Choosing an item produces the same `EventType::Command` flow as a
button — one handler for the whole app.

## 6.6 Drawing

All coordinates are **relative to the client area**.

```cpp
void clear(Color background) const;
void draw_text(i32 x, i32 y, const char* text, Color fg, Color bg = Silver) const;
void draw_rect(const Rect& r, Color fill) const;
void draw_frame(const Rect& r, Color border) const;   // raised 1px frame
void draw_pixel(i32 x, i32 y, Color c) const;
void present();    // push the frame to the screen
```

`Color` is the 16-slot Barks palette (`Black…White`); always use the
named slots, never raw numbers, so ZDOS themes keep working. The full
table is in the appendix (guide 9).

Draw everything you need, then call `present()` **once** per frame —
on ZDOS this composites your window; in terminal mode it repaints the
panel.

## 6.7 Events

```cpp
struct Event {
    EventType type;      // None Quit MouseMove MouseDown MouseUp
                         // KeyDown KeyUp Resize Command Paint
    i32 x, y;            // mouse position / new size on Resize
    i32 button;          // mouse mask (1 left, 2 middle, 4 right)
                         // or key code on KeyDown/KeyUp
    u32 command_id;      // valid when type == Command
};
```

Two ways to receive them:

**a) The standard loop (recommended)**

```cpp
bool gui::run(Window& w, bool (*on_command)(u32 command_id));
```

It blocks until the window closes, repaints on `Paint`/`Resize`,
dispatches menu/button activations to your callback, and returns
`false` when the window was closed.

**b) Manual polling**

```cpp
Event ev;
while (window.poll_event(ev)) {
    switch (ev.type) {
    case EventType::Command: /* ... */ break;
    case EventType::KeyDown: /* ev.button is the key */ break;
    case EventType::Quit:    return;
    default: break;
    }
}
```

Special key codes live in `zanop::gui::Key`: `Enter Escape Backspace
Tab Up Down Left Right Home End Delete`.

## 6.8 Menu handling in the standard loop

`gui::run` forwards menu and button commands to the same callback.
Return `false` from the callback to close the window (the "Quit" menu
item pattern from 6.1).

## 6.9 Detecting the environment

```cpp
if (gui::server_available()) {
    // real Barks window server (/dev/barks on ZDOS)
} else {
    // terminal fallback is active
}
```

Apps that must behave differently (e.g. hide mouse hints in terminal
mode) use this once at startup; the drawing/event code stays the same.

Next: guide 7 collects complete recipes — dialogs, menus + toolbar,
a paint mini-app, and a settings form.
