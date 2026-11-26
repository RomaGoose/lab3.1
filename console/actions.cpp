#include "console_state.hpp"
#include "generator.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <limits>
#include <random>
#include <string_view>
#include <system_error>
#include <utility>

namespace {

constexpr std::array order_values = {
    traversal_order::root_left_right, traversal_order::root_right_left,
    traversal_order::left_right_root, traversal_order::left_root_right,
    traversal_order::right_left_root, traversal_order::right_root_left
};

std::size_t name_length(std::string_view name) {

    auto length = std::count_if(name.begin(), name.end(), [](unsigned char byte) {
        return (byte & 0xc0) != 0x80;
    });

    return static_cast<std::size_t>(length);
}

std::optional<int> parse_number(std::string_view input) {
    auto first = input.find_first_not_of(" \t\n\r\f\v");
    if (first == std::string_view::npos) return std::nullopt;
    auto last = input.find_last_not_of(" \t\n\r\f\v");
    input = input.substr(first, last - first + 1);

    if (input.front() == '+') {
        input.remove_prefix(1);
        if (input.empty() || input.front() == '-' || input.front() == '+')
            return std::nullopt;
    }

    int value = 0;
    auto [end, error] = std::from_chars(input.data(), input.data() + input.size(), value);
    if (error != std::errc{} || end != input.data() + input.size())
        return std::nullopt;
    return value;
}

}

void console_state::insert_value() {
    auto value = read_value();
    if (!value) return;
    if (selected_mode == 1 && name.find_first_not_of(" \t\n\r\f\v") == std::string::npos) {
        input_error = true;
        message = "Введите имя.";
        return;
    }

    bool inserted = selected_mode == 0
        ? numbers.current().insert(*value) : records.current().insert(*value, name);
    message = (inserted ? "Добавлено: " : "Уже есть: ") + std::to_string(*value);
}

void console_state::find_value() {
    auto value = read_value();
    if (!value) return;
    if (selected_mode == 0) {
        message = (numbers.current().contains(*value) ? "Найдено: " : "Не найдено: ") +
            std::to_string(*value);
        return;
    }

    auto found = records.current().find(*value);
    message = found
        ? "Найдено: " + std::to_string(*value) + ": " + found->get()
        : "Не найдено: " + std::to_string(*value);
}

void console_state::erase_value() {
    auto value = read_value();
    if (!value) return;
    bool erased = selected_mode == 0
        ? numbers.current().erase(*value) : records.current().erase(*value);
    message = (erased ? "Удалено: " : "Не найдено: ") + std::to_string(*value);
}

void console_state::erase_tree() {

    if (selected_mode == 0)
        numbers.erase_selected();
    else
        records.erase_selected();

    input_error = false;
    message = "Дерево удалено.";
}

void console_state::generate_values() {

    auto count = parse_number(count_text);
    auto minimum = parse_number(minimum_text);
    auto maximum = parse_number(maximum_text);
    auto seed = parse_number(seed_text);
    input_error = true;

    if (!count || *count < 0 || !seed || *seed < 0) {
        message = "Количество и seed: целые от 0 до " +
            std::to_string(std::numeric_limits<int>::max()) + ".";
        return;
    }
    if (!minimum || !maximum) {
        message = "Границы должны быть целыми числами от " +
            std::to_string(std::numeric_limits<int>::min()) + " до " +
            std::to_string(std::numeric_limits<int>::max()) + ".";
        return;
    }

    try {
        auto tree = generate_tree(*count, *minimum, *maximum, *seed);

        std::random_device random;
        std::uniform_int_distribution<int> seeds(0, std::numeric_limits<int>::max() - 1);
        int next_seed = seeds(random);
        if (next_seed >= *seed) ++next_seed;

        auto next_seed_text = std::to_string(next_seed);
        numbers.current() = std::move(tree);
        seed_text = std::move(next_seed_text);
    } catch (const std::exception& error) {
        message = error.what();
        return;
    }

    input_error = false;
    message = "Числовое дерево обновлено: " + std::to_string(*count) +
        ", seed: " + std::to_string(*seed);
}

void console_state::map_tree() {

    auto order = selected_traversal_order();
    if (selected_mode == 0) {
        const auto& tree = numbers.current();
        if (tree.contains(std::numeric_limits<int>::min())) {
            input_error = true;
            message = "Модуль минимального int не помещается в int.";
            return;
        }

        bool has_negative = tree.reduce(false, [](bool found, int key) {
            return found || key < 0;
        }, order);

        auto mapped = has_negative
            ? tree.map([](int key) { return std::abs(key); }, order)
            : tree;
        numbers.append(std::move(mapped), "Map |x|");
    } else {
        auto mapped = records.current().map([](const std::string& name) {
            return name + '!';
        }, order);
        records.append(std::move(mapped), "Map");
    }

    input_error = false;
    message = "Map: добавлено новое дерево.";
}

void console_state::increment_keys() {

    const auto& tree = numbers.current();
    if (tree.contains(std::numeric_limits<int>::max())) {
        input_error = true;
        message = "Максимальный int нельзя увеличить на 1.";
        return;
    }

    auto mapped = tree.map([](int key) { return key + 1; }, selected_traversal_order());
    numbers.append(std::move(mapped), "Map +1");

    input_error = false;
    message = "Map +1: добавлено новое дерево.";
}

void console_state::filter_tree() {

    auto minimum = parse_number(threshold);
    if (!minimum || (selected_mode == 1 && *minimum < 0)) {
        input_error = true;
        message = selected_mode == 0
            ? "Введите целый порог." : "Введите неотрицательную длину имени.";
        return;
    }

    auto order = selected_traversal_order();
    if (selected_mode == 0) {
        auto filtered = numbers.current().filter([limit = *minimum](int key) {
            return key >= limit;
        }, order);
        numbers.append(std::move(filtered), "Filter");
    } else {
        auto limit = static_cast<std::size_t>(*minimum);
        auto filtered = records.current().filter([limit](int, const std::string& name) {
            return name_length(name) >= limit;
        }, order);
        records.append(std::move(filtered), "Filter");
    }

    input_error = false;
    message = "Filter: добавлено новое дерево.";
}

void console_state::reduce_tree() {

    auto order = selected_traversal_order();
    input_error = false;
    if (selected_mode == 0) {
        auto sum = numbers.current().reduce(std::int64_t{0},
            [](std::int64_t acc, int key) { return acc + key; }, order);
        message = "Reduce: сумма ключей — " + std::to_string(sum);
    } else {
        auto sum = records.current().reduce(std::size_t{0},
            [](std::size_t acc, const std::string& name) {
                return acc + name_length(name);
            }, order);
        message = "Reduce: сумма длин имён — " + std::to_string(sum);
    }
}

traversal_order console_state::selected_traversal_order() const {

    return order_values[selected_order];
}

std::optional<int> console_state::read_value() {
    auto value = parse_number(number);
    input_error = !value.has_value();
    if (input_error) {
        message = "Введите целое число от " +
            std::to_string(std::numeric_limits<int>::min()) + " до " +
            std::to_string(std::numeric_limits<int>::max()) + ".";
    }
    return value;
}
