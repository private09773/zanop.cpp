// gui_demo.cpp - a ZDOS GUI app with buttons, menus and widgets.
//
// Demonstrates the zanop::gui toolkit: a window with a menu bar (File,
// Help), buttons, a checkbox and a label. Runs natively under the Barks
// GUI on Zanop Desktop OS and falls back to terminal rendering on host
// builds.
#include <zanop.hpp>

using namespace zanop;
using namespace zanop::gui;

// Command ids reported by menu items and buttons.
enum : u32 {
    CMD_NEW = 1,
    CMD_QUIT,
    CMD_ABOUT,
    CMD_HELLO,
};

namespace {

const MenuItem kFileItems[] = {
    {"New", CMD_NEW, "Ctrl+N"},
    {nullptr, 0, nullptr, true}, // separator
    {"Quit", CMD_QUIT, "Alt+F4"},
};
const MenuItem kHelpItems[] = {
    {"About", CMD_ABOUT},
};
const Menu kMenus[] = {
    {"File", kFileItems, 3},
    {"Help", kHelpItems, 1},
};

Window window;
Widget status_label;

bool on_command(u32 id) {
    switch (id) {
    case CMD_HELLO:
        window.draw_rect(Rect{8, 60, 180, 20}, Color::Silver);
        window.draw_text(12, 64, "Hello from ZDOS!", Color::Navy);
        window.present();
        break;
    case CMD_ABOUT:
        window.draw_text(12, 80, "gui_demo 1.0 - Zanop SDK", Color::Navy);
        window.present();
        break;
    case CMD_NEW:
        window.clear(Color::Silver);
        window.present();
        break;
    case CMD_QUIT:
        return false; // close the window
    default:
        break;
    }
    return true;
}

} // namespace

int zanop_main(const zanop::AppArgs&) {
    window.create("ZDOS Demo", 320, 200);
    window.set_menu_bar(MenuBar{kMenus, 2});

    window.add_widget(Widget{WidgetKind::Label, Rect{12, 24, 160, 16},
                             "Zanop Desktop OS GUI demo"});
    window.add_widget(Widget{WidgetKind::Button, Rect{12, 48, 80, 24},
                             "Hello", CMD_HELLO});
    window.add_widget(Widget{WidgetKind::Button, Rect{100, 48, 80, 24},
                             "Clear", CMD_NEW});
    window.add_widget(Widget{WidgetKind::Button, Rect{188, 48, 80, 24},
                             "Quit", CMD_QUIT});
    window.add_widget(Widget{WidgetKind::CheckBox, Rect{12, 80, 120, 16},
                             "Enable feature", 0});
    window.add_widget(Widget{WidgetKind::TextInput, Rect{12, 104, 160, 20},
                             "type here..."});

    window.clear(Color::Silver);
    window.present();

    gui::run(window, on_command);
    return 0;
}

ZANOP_APP("gui_demo", "1.0", "Zanop Technologies")
