#include "app.hpp"
#include "print_tree.hpp"

#include <ftxui/component/component.hpp>
#include <ftxui/component/component_options.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>

#include <algorithm>
#include <sstream>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

using namespace ftxui;

namespace {

const std::vector<std::string> modes = {"Числа", "Записи"};
const std::vector<std::string> orders = {"КЛП", "КПЛ", "ЛПК", "ЛКП", "ПЛК", "ПКЛ"};

Component generation_fields(console_state& state, Component previous, Component next) {

    auto submit = [&state] { state.generate_values(); };
    InputOption options;
    options.multiline = false;
    options.on_enter = submit;

    auto count = Input(&state.count_text, "10", options);
    auto minimum = Input(&state.minimum_text, "-99", options);
    auto maximum = Input(&state.maximum_text, "99", options);
    auto seed = Input(&state.seed_text, "42", options);
    auto generate = Button("Сгенерировать", submit, ButtonOption::Ascii());

    auto fields = Container::Vertical({count, minimum, maximum, seed, generate});
    fields = Renderer(fields, [=] {
        return vbox({
            separator(),
            text("Генерация чисел") | bold,
            text("Количество"), count->Render() | border,
            text("От (включительно)"), minimum->Render() | border,
            text("До (включительно)"), maximum->Render() | border,
            text("Seed"), seed->Render() | border,
            text("Заменит текущее дерево") | dim,
            generate->Render()
        });
    });
    fields |= CatchEvent([count, generate, previous, next](Event event) {
        if (event == Event::Tab && generate->Focused()) {
            next->TakeFocus();
            return true;
        }
        if (event == Event::TabReverse && count->Focused()) {
            previous->TakeFocus();
            return true;
        }

        return false;
    });

    return Maybe(fields, [&state] { return state.selected_mode == 0; });
}

template<class Tree>
Element render_tree(const Tree& tree, traversal_order order) {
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
        paragraph("Результат обхода: " + result)
    }) | flex;
}

}

Component console_app::make_panels(std::function<void()> on_exit) {

    auto mode_options = MenuOption::Toggle();
    mode_options.on_change = [this] {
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

    auto controls = controls_panel(mode, exit);
    auto trees = tree_panel(picker, erase);
    auto panels = Container::Vertical({controls, trees});
    panels = Renderer(panels, [controls, trees] {
        return hbox({controls->Render(), trees->Render()});
    });
    panels |= CatchEvent([mode, exit, picker, erase](Event event) {
        if (event == Event::Tab) {
            if (exit->Focused())
                picker->TakeFocus();
            else if (picker->Focused())
                erase->TakeFocus();
            else if (erase->Focused())
                mode->TakeFocus();
            else
                return false;
            return true;
        }
        if (event == Event::TabReverse) {
            if (mode->Focused())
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

Component console_app::controls_panel(Component mode, Component exit) {

    auto insert_value = [this] { state.insert_value(); };
    InputOption options;
    options.multiline = false;
    options.on_enter = insert_value;
    auto input = Input(&state.number, "Например: 7", options);
    auto name_input = Input(&state.name, "Иван Иванов", options);
    auto name_field = Renderer(name_input, [name_input] {
        return vbox({text("Имя"), name_input->Render() | border});
    });
    name_field = Maybe(name_field, [this] { return state.selected_mode == 1; });

    auto insert = Button("Вставить", insert_value, ButtonOption::Ascii());
    auto find = Button("Найти", [this] { state.find_value(); }, ButtonOption::Ascii());
    auto erase = Button("Удалить", [this] { state.erase_value(); }, ButtonOption::Ascii());
    auto order = Dropdown(&orders, &state.selected_order);

    auto map_tree = [this] { state.map_tree(); };
    auto show_numbers = [this] { return state.selected_mode == 0; };
    auto map_absolute = Maybe(Button("Map |x|", map_tree, ButtonOption::Ascii()), show_numbers);
    auto map_increment = Maybe(
        Button("Map +1", [this] { state.increment_keys(); }, ButtonOption::Ascii()),
        show_numbers
    );
    auto map_names = Maybe(
        Button("Map: добавить !", map_tree, ButtonOption::Ascii()),
        [this] { return state.selected_mode == 1; }
    );
    auto filter_tree = [this] { state.filter_tree(); };
    InputOption filter_options;
    filter_options.multiline = false;
    filter_options.on_enter = filter_tree;
    auto threshold = Input(&state.threshold, "0", filter_options);
    auto filter = Button("Filter", filter_tree, ButtonOption::Ascii());
    auto reduce = Button("Reduce", [this] { state.reduce_tree(); }, ButtonOption::Ascii());
    auto generation = generation_fields(state, order, map_absolute);

    mode |= CatchEvent([input](Event event) {
        if (event != Event::Tab) return false;

        input->TakeFocus();
        return true;
    });

    auto controls = Container::Vertical({
        mode, input, name_field, insert, find, erase, order, generation,
        map_absolute, map_increment, map_names, filter, threshold, reduce, exit
    });
    return Renderer(controls, [=, this] {
        auto maps = state.selected_mode == 0
            ? hbox({map_absolute->Render(), map_increment->Render()}) : map_names->Render();

        fields_content = vbox({
            text("Режим"),
            mode->Render(),
            separator(),
            text(state.selected_mode == 0 ? "Число" : "ID"),
            input->Render() | border,
            name_field->Render(),
            text("Enter — вставить") | dim,
            insert->Render(),
            find->Render(),
            erase->Render(),
            separator(),
            text("Порядок обхода"),
            order->Render(),
            generation->Render(),
            separator(),
            text("Операции над деревом") | bold,
            maps,
            filter->Render(),
            text(state.selected_mode == 0 ? "Минимальный ключ" : "Минимальная длина имени"),
            threshold->Render() | border,
            reduce->Render(),
            text(state.selected_mode == 0 ? "Сумма ключей" : "Сумма длин имён") | dim
        });
        auto fields = fields_content;
        if (scroll_position)
            fields = fields | focusPosition(0, *scroll_position);
        fields = fields | vscroll_indicator | yframe | flex | reflect(fields_box);

        return vbox({
            text("Управление") | bold,
            separator(),
            fields,
            separator(),
            exit->Render()
        }) | size(WIDTH, EQUAL, 28) | border;
    });
}

Component console_app::tree_panel(Component picker, Component erase) {

    auto panel = Container::Vertical({picker, erase});

    return Renderer(panel, [this, picker, erase] {
        auto order = state.selected_traversal_order();
        auto tree = state.selected_mode == 0
            ? render_tree(state.numbers.current(), order)
            : render_tree(state.records.current(), order);

        return vbox({
            text("Деревья") | bold,
            hbox({picker->Render() | flex, erase->Render() | center}),
            separator(),
            tree
        }) | flex | border;
    });
}

bool console_app::scroll_fields(Event& event) {
    if (!event.is_mouse()) {
        scroll_position.reset();
        return false;
    }

    const auto& mouse = event.mouse();
    if (mouse.button != Mouse::WheelUp && mouse.button != Mouse::WheelDown) {
        if (mouse.motion == Mouse::Pressed) scroll_position.reset();
        return false;
    }
    if (!fields_content || !fields_box.Contain(mouse.x, mouse.y)) return false;

    auto requirement = fields_content->requirement();
    int height = fields_box.y_max - fields_box.y_min;
    int maximum = std::max(0, requirement.min_y - height - 1);
    int center = scroll_position.value_or(
        (requirement.focused.box.y_min + requirement.focused.box.y_max) / 2
    );
    int offset = std::clamp(center - height / 2, 0, maximum);
    int step = mouse.button == Mouse::WheelDown ? 3 : -3;
    scroll_position = std::clamp(offset + step, 0, maximum) + height / 2;
    return true;
}
