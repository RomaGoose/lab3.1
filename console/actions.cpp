#include "console_state.hpp"
#include "generator.hpp"

#include <charconv>
#include <limits>
#include <stdexcept>
#include <string_view>
#include <system_error>

namespace {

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
        numbers.current() = generate_tree(*count, *minimum, *maximum, *seed);
    } catch (const std::invalid_argument& error) {
        message = error.what();
        return;
    }
    input_error = false;
    message = "Числовое дерево обновлено: " + std::to_string(*count) +
        ", seed: " + std::to_string(*seed);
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
