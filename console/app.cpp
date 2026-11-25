#include "app.hpp"

#include <ftxui/component/app.hpp>
#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>

#include <unistd.h>

int console_app::run() {
    using namespace ftxui;

    if (!isatty(STDIN_FILENO)) return 0;

    auto terminal = App::Fullscreen();
    auto controls = controls_panel(terminal.ExitLoopClosure());
    auto screen = Renderer(controls, [this, controls] {
        return vbox({
            text("AVL-дерево") | bold | center,
            hbox({controls->Render(), tree_panel()}) | flex,
            paragraph(state.message) | color(state.input_error ? Color::Red : Color::Green),
            text("Tab — переход · Enter — действие · Esc / Ctrl+D — выход") | dim
        });
    });

    screen |= CatchEvent([this, &terminal](Event event) {
        if (scroll_fields(event)) return true;
        if (event != Event::Escape && event != Event::CtrlD) return false;
        terminal.Exit();
        return true;
    });

    terminal.Loop(screen);
    return 0;
}
