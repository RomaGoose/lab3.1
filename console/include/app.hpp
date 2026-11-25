#pragma once

#include "console_state.hpp"

#include <ftxui/component/component_base.hpp>
#include <ftxui/screen/box.hpp>

#include <functional>
#include <optional>

class console_app {
    private:
        console_state state;
        ftxui::Box fields_box{};
        ftxui::Element fields_content;
        std::optional<int> scroll_position;

    public:
        int run();

    private:
        ftxui::Component controls_panel(std::function<void()> on_exit);
        ftxui::Element tree_panel() const;
        bool scroll_fields(ftxui::Event& event);
};
