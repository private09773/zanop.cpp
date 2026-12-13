# Guide 7 — GUI Cookbook

Working recipes built only from the API in guide 6. Each one compiles
as-is against the SDK; combine them freely.

## 7.1 Recipe: message dialog

```cpp
#include <zanop.hpp>
using namespace zanop;
using namespace zanop::gui;

enum : u32 { CMD_OK = 100 };

static void show_message(const char* title, const char* message) {
    Window dlg;
    dlg.create(title, 260, 120);
    dlg.clear(Color::Silver);
    dlg.draw_text(16, 20, message, Color::Black);
    dlg.add_widget(Widget{WidgetKind::Button, Rect{90, 70, 80, 24},
                          "OK", CMD_OK});
    dlg.present();
    gui::run(dlg, [](u32 id) { return id != CMD_OK; });
}
```

Because `gui::run` blocks until the window closes, `show_message`
behaves modally. (The lambda-to-function-pointer conversion works
because the body captures nothing.)

## 7.2 Recipe: menu bar + toolbar row

```cpp
enum : u32 { CMD_OPEN = 1, CMD_SAVE, CMD_RUN, CMD_EXIT };

static const MenuItem kFileItems[] = {
    {"Open", CMD_OPEN, "Ctrl+O"},
    {"Save", CMD_SAVE, "Ctrl+S"},
    {nullptr, 0, nullptr, true},
    {"Exit", CMD_EXIT, "Alt+F4"},
};
static const MenuItem kProjItems[] = { {"Run", CMD_RUN, "F5"} };
static const Menu kMenus[] = {
    {"File", kFileItems, 4},
    {"Project", kProjItems, 1},
};

void build_chrome(Window& w) {
    w.set_menu_bar(MenuBar{kMenus, 2});
    // Toolbar: buttons under the menu row.
    w.add_widget(Widget{WidgetKind::Button, Rect{  8, 26, 64, 22}, "Open", CMD_OPEN});
    w.add_widget(Widget{WidgetKind::Button, Rect{ 80, 26, 64, 22}, "Save", CMD_SAVE});
    w.add_widget(Widget{WidgetKind::Button, Rect{152, 26, 64, 22}, "Run",  CMD_RUN});
}

bool on_command(u32 id) {
    switch (id) {
    case CMD_OPEN: /* ... */ break;
    case CMD_SAVE: /* ... */ break;
    case CMD_RUN:  /* ... */ break;
    case CMD_EXIT: return false;
    }
    return true;
}
```

## 7.3 Recipe: settings form with a checkbox

```cpp
enum : u32 { CMD_APPLY = 10, CMD_CLOSE = 11 };

Window w;
Widget* checkbox;

bool on_command(u32 id) {
    if (id == CMD_APPLY) {
        bool enabled = checkbox->checked();      // read the toggle
        // ... persist with fs::write_file (guide 4)
    }
    return id != CMD_CLOSE;                       // false closes the window
}

void open_settings() {
    w.create("Settings", 280, 160);
    checkbox = &w.add_widget(
        Widget{WidgetKind::CheckBox, Rect{16, 24, 160, 16},
               "Enable autosave", 0});
    w.add_widget(Widget{WidgetKind::Button, Rect{16, 110, 80, 24},
                        "Apply", CMD_APPLY});
    w.add_widget(Widget{WidgetKind::Button, Rect{104, 110, 80, 24},
                        "Close", CMD_CLOSE});
    w.clear(Color::Silver);
    w.present();
    gui::run(w, on_command);
}
```

Checkboxes with `command_id == 0` still toggle visually when clicked
but never fire commands; give them an id if you want instant
apply-on-toggle behaviour.

## 7.4 Recipe: painting mini-app

Custom drawing + mouse events with manual polling:

```cpp
int zanop_main(const zanop::AppArgs&) {
    Window w;
    w.create("Paint", 320, 240);
    w.clear(Color::White);
    w.present();

    Event ev;
    bool drawing = false;
    while (w.poll_event(ev)) {
        switch (ev.type) {
        case EventType::MouseDown:
            drawing = (ev.button & 1) != 0;
            w.draw_pixel(ev.x, ev.y, Color::Black);
            w.present();
            break;
        case EventType::MouseMove:
            if (drawing) {
                w.draw_rect(Rect{ev.x - 1, ev.y - 1, 3, 3}, Color::Black);
                w.present();
            }
            break;
        case EventType::MouseUp:
            drawing = false;
            break;
        case EventType::Quit:
            return 0;
        default:
            break;
        }
    }
    return 0;
}

ZANOP_APP("paint", "1.0", "Zanop Technologies")
```

## 7.5 Recipe: keyboard-driven list selection

In terminal mode (and on ZDOS with the keyboard) you drive focus with
Tab/Enter; for full control poll keys yourself:

```cpp
// items shown as a simple vertical menu
enum : u32 { CMD_ITEM_A = 1, CMD_ITEM_B, CMD_ITEM_C };
static const char* kItems[] = {"Alpha", "Beta", "Gamma"};
static const u32 kIds[] = {CMD_ITEM_A, CMD_ITEM_B, CMD_ITEM_C};

int selected = 0;

void repaint(Window& w) {
    for (usize i = 0; i < 3; ++i) {
        Color fg = (static_cast<int>(i) == selected) ? Color::White : Color::Black;
        Color bg = (static_cast<int>(i) == selected) ? Color::Navy  : Color::Silver;
        w.draw_rect(Rect{10, 30 + 16 * static_cast<i32>(i), 120, 14}, bg);
        w.draw_text(14, 32 + 16 * static_cast<i32>(i), kItems[i], fg, bg);
    }
    w.present();
}

// in the event loop:
case EventType::KeyDown:
    if (ev.button == Key::Down)  { selected = (selected + 1) % 3; repaint(w); }
    if (ev.button == Key::Up)    { selected = (selected + 2) % 3; repaint(w); }
    if (ev.button == Key::Enter) { /* activate kIds[selected] */ }
    break;
```

## 7.6 Recipe: mixing GUI and filesystem

A "save state" handler that survives restarts:

```cpp
bool on_command(u32 id) {
    if (id == CMD_SAVE) {
        const char* state = "window=320x200\nautosave=on\n";
        zanop::fs::write_file("/data/myapp.state", state, 30);
        window.draw_text(12, 180, "Saved.", Color::Green);
        window.present();
    }
    if (id == CMD_LOAD) {
        char buf[256]; u64 n = 0;
        if (zanop::fs::read_file("/data/myapp.state", buf, sizeof buf - 1, &n)) {
            buf[n] = '\0';
            // ... parse and apply
        }
    }
    return true;
}
```

## 7.7 Style rules for ZDOS apps

1. **Use palette slots, not raw colours** — themes re-map the 16 slots.
2. **One `present()` per frame** — batching keeps ZDOS compositing fast.
3. **Borrow static strings** for titles, labels and menu items.
4. **Centralise command ids** in one enum; menus and buttons share it.
5. **Degrade, don't crash** — the toolkit already falls back to
   terminal mode; write handlers that work without a mouse.
