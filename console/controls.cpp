#include "app.hpp"

#include <ftxui/component/component.hpp>
#include <ftxui/component/component_options.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>

#include <algorithm>
#include <array>
#include <string>
#include <utility>

using namespace ftxui;

namespace {

struct control_tab {
    Component view;
    Component first;
    Component last;
};

control_tab element_fields(console_state& state) {

    auto insert_value = [&state] { state.insert_value(); };
    InputOption options;
    options.multiline = false;
    options.on_enter = insert_value;
    auto input = Input(&state.number, "Например: 7", options);
    auto name = Input(&state.name, "Иван Иванов", options);
    auto name_field = Renderer(name, [name] {
        return vbox({text("Имя"), name->Render() | border});
    });
    name_field = Maybe(name_field, [&state] { return state.selected_mode == 1; });

    auto insert = Button("Вставить", insert_value, ButtonOption::Ascii());
    auto find = Button("Найти", [&state] { state.find_value(); }, ButtonOption::Ascii());
    auto erase = Button("Удалить", [&state] { state.erase_value(); }, ButtonOption::Ascii());
    auto fields = Container::Vertical({input, name_field, insert, find, erase});
    fields = Renderer(fields, [=, &state] {
        return vbox({
            text(state.selected_mode == 0 ? "Число" : "ID"),
            input->Render() | border,
            name_field->Render(),
            text("Enter — вставить") | dim,
            insert->Render(),
            find->Render(),
            erase->Render()
        });
    });

    return {fields, input, erase};
}

control_tab generation_fields(console_state& state) {

    auto submit = [&state] { state.generate_values(); };
    InputOption options;
    options.multiline = false;
    options.on_enter = submit;

    auto count = Input(&state.count_text, "10", options);
    auto minimum = Input(&state.minimum_text, "-99", options);
    auto maximum = Input(&state.maximum_text, "99", options);
    auto seed = Input(&state.seed_text, "42", options);
    auto generate = Button("Сгенерировать", submit, ButtonOption::Ascii());

    auto fields = Container::Vertical({count, seed, minimum, maximum, generate});
    fields = Renderer(fields, [=] {
        return vbox({
            hbox({
                vbox({text("Количество"), count->Render() | border}) | flex,
                vbox({text("Seed"), seed->Render() | border}) | flex
            }),
            hbox({
                vbox({text("От (вкл.)"), minimum->Render() | border}) | flex,
                vbox({text("До (вкл.)"), maximum->Render() | border}) | flex
            }),
            text("Заменит текущее дерево") | dim,
            generate->Render()
        });
    });

    return {fields, count, generate};
}

control_tab operation_fields(console_state& state) {

    auto map_tree = [&state] { state.map_tree(); };
    auto first_map = Container::Tab({
        Button("Map |x|", map_tree, ButtonOption::Ascii()),
        Button("Map: добавить !", map_tree, ButtonOption::Ascii())
    }, &state.selected_mode);
    auto increment = Maybe(
        Button("Map +1", [&state] { state.increment_keys(); }, ButtonOption::Ascii()),
        [&state] { return state.selected_mode == 0; }
    );

    auto filter_tree = [&state] { state.filter_tree(); };
    InputOption options;
    options.multiline = false;
    options.on_enter = filter_tree;
    auto threshold = Input(&state.threshold, "0", options);
    auto filter = Button("Filter", filter_tree, ButtonOption::Ascii());
    auto reduce = Button("Reduce", [&state] { state.reduce_tree(); }, ButtonOption::Ascii());
    auto fields = Container::Vertical({first_map, increment, filter, threshold, reduce});
    fields = Renderer(fields, [=, &state] {
        return vbox({
            hbox({first_map->Render(), increment->Render()}),
            filter->Render(),
            text(state.selected_mode == 0 ? "Минимальный ключ" : "Минимальная длина имени"),
            threshold->Render() | border,
            reduce->Render(),
            text(state.selected_mode == 0 ? "Сумма ключей" : "Сумма длин имён") | dim
        });
    });

    return {fields, first_map, reduce};
}

}

Component console_app::controls_panel(Component mode, Component exit) {

    auto tab_button = [this](std::string label, control_tab_index tab) {
        ButtonOption options;
        options.transform = [this, tab](const EntryState& entry) {
            auto title = text(entry.label);
            if (selected_tab == tab) title = title | bold | underlined;
            if (entry.focused) title |= inverted;

            return title;
        };

        return Button(std::move(label), [this, tab] {
            selected_tab = tab;
            scroll_position.reset();
        }, options);
    };

    auto elements = tab_button("Элементы", elements_tab);
    auto generation = Maybe(tab_button("Генерация", generation_tab),
        [this] { return state.selected_mode == 0; });
    auto operations = tab_button("Операции", operations_tab);
    const std::array forms = {
        element_fields(state), generation_fields(state), operation_fields(state)
    };
    auto form = Container::Tab({
        forms[elements_tab].view, forms[generation_tab].view, forms[operations_tab].view
    }, &selected_tab);

    auto controls = Container::Vertical({mode, elements, generation, operations, form, exit});
    controls |= CatchEvent([=, this](Event event) {
        const auto& active = forms[selected_tab];
        if (event == Event::Tab) {
            if (mode->Focused())
                elements->TakeFocus();
            else if (operations->Focused())
                active.first->TakeFocus();
            else if (active.last->Focused())
                exit->TakeFocus();
            else
                return false;
            return true;
        }
        if (event == Event::TabReverse) {
            if (exit->Focused())
                active.last->TakeFocus();
            else if (active.first->Focused())
                operations->TakeFocus();
            else
                return false;
            return true;
        }

        return false;
    });

    return Renderer(controls, [=, this] {
        Elements tabs = {elements->Render(), separator()};
        if (state.selected_mode == 0) {
            tabs.push_back(generation->Render());
            tabs.push_back(separator());
        }
        tabs.push_back(operations->Render());

        fields_content = form->Render();
        auto fields = fields_content;
        if (scroll_position)
            fields = fields | focusPosition(0, *scroll_position);
        fields = fields | vscroll_indicator | yframe | flex | reflect(fields_box);

        return vbox({
            text("Управление") | bold,
            mode->Render(),
            separator(),
            hbox(std::move(tabs)),
            separator(),
            fields,
            separator(),
            exit->Render()
        }) | size(WIDTH, EQUAL, 30) | border;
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
