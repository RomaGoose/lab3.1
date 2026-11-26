#pragma once

#include "console_state.hpp"

#include <ftxui/component/component_base.hpp>
#include <ftxui/screen/box.hpp>

#include <functional>
#include <optional>

class console_app {
    private:
        enum control_tab_index {
            elements_tab,
            generation_tab,
            operations_tab
        };

        console_state state;
        int selected_tab = elements_tab;
        ftxui::Box fields_box{};
        ftxui::Element fields_content;
        std::optional<int> scroll_position;

    public:
        int run();

    private:
        ftxui::Component make_panels(std::function<void()> on_exit);
        ftxui::Component controls_panel(ftxui::Component mode, ftxui::Component exit);
        ftxui::Component tree_panel(
            ftxui::Component picker, ftxui::Component erase, ftxui::Component order
        );
        bool scroll_fields(ftxui::Event& event);
};
