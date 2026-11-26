#include "app.hpp"
#include "print_tree.hpp"

#include <ftxui/component/component.hpp>
#include <ftxui/component/component_options.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>

#include <sstream>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

using namespace ftxui;

namespace {

const std::vector<std::string> modes = {"Числа", "Записи"};
const std::vector<std::string> orders = {"КЛП", "КПЛ", "ЛПК", "ЛКП", "ПЛК", "ПКЛ"};

template<class Tree>
Element render_tree(const Tree& tree, traversal_order order, Element order_picker) {

    auto formatter = [](std::ostream& stream, int key, const auto& value) {
        stream << key;
        if constexpr (std::is_same_v<std::remove_cvref_t<decltype(value)>, std::string>)
            stream << ": " << value;
    };

    std::ostringstream output;
    print_tree(tree, output, formatter);
    std::istringstream rows(output.str());
    Elements lines;
    for (std::string line; std::getline(rows, line);)
        lines.push_back(text(line));

    std::ostringstream traversal;
    bool first = true;
    tree.traverse(order, [&](int key, const auto& value) {
        if (!first) traversal << ' ';
        formatter(traversal, key, value);
        first = false;
    });

    std::string result = tree.empty() ? "(пусто)" : traversal.str();

    return vbox({
        vbox(lines) | frame | flex,
        separator(),
        text("Размер: " + std::to_string(tree.size())),
        hbox({text("Порядок обхода "), std::move(order_picker)}),
        paragraph("Результат обхода: " + result)
    }) | flex;
}

}

Component console_app::make_panels(std::function<void()> on_exit) {

    auto mode_options = MenuOption::Toggle();
    mode_options.on_change = [this] {
        if (state.selected_mode == 1 && selected_tab == generation_tab)
            selected_tab = elements_tab;
        scroll_position.reset();
        state.message = "Готово";
        state.input_error = false;
    };
    auto mode = Menu(&modes, &state.selected_mode, mode_options);
    auto exit = Button("Выход", std::move(on_exit));
    auto picker = Container::Tab({
        Dropdown(&state.numbers.labels, &state.numbers.selected),
        Dropdown(&state.records.labels, &state.records.selected)
    }, &state.selected_mode);
    auto erase = Button("Удалить дерево", [this] { state.erase_tree(); }, ButtonOption::Ascii());
    auto order = Dropdown(&orders, &state.selected_order);

    auto controls = controls_panel(mode, exit);
    auto trees = tree_panel(picker, erase, order);
    auto panels = Container::Vertical({controls, trees});
    panels = Renderer(panels, [controls, trees] {
        return hbox({controls->Render(), trees->Render()});
    });
    panels |= CatchEvent([mode, exit, picker, erase, order](Event event) {
        if (event == Event::Tab) {
            if (exit->Focused())
                picker->TakeFocus();
            else if (picker->Focused())
                erase->TakeFocus();
            else if (erase->Focused())
                order->TakeFocus();
            else if (order->Focused())
                mode->TakeFocus();
            else
                return false;
            return true;
        }
        if (event == Event::TabReverse) {
            if (mode->Focused())
                order->TakeFocus();
            else if (order->Focused())
                erase->TakeFocus();
            else if (picker->Focused())
                exit->TakeFocus();
            else
                return false;
            return true;
        }

        return false;
    });

    return panels;
}

Component console_app::tree_panel(Component picker, Component erase, Component order) {

    auto panel = Container::Vertical({picker, erase, order});

    return Renderer(panel, [this, picker, erase, order] {
        auto traversal = state.selected_traversal_order();
        auto order_picker = order->Render();
        auto tree = state.selected_mode == 0
            ? render_tree(state.numbers.current(), traversal, std::move(order_picker))
            : render_tree(state.records.current(), traversal, std::move(order_picker));

        return vbox({
            text("Деревья") | bold,
            hbox({picker->Render() | flex, erase->Render() | center}),
            separator(),
            tree
        }) | flex | border;
    });
}
