#pragma once

#include "avl_tree.hpp"

#include <optional>
#include <string>

struct console_state {
    avl_set<int> numbers;
    avl_map<int, std::string> records;
    int selected_mode = 0;
    int selected_order = 3;

    std::string number;
    std::string name;
    std::string count_text = "10";
    std::string minimum_text = "0";
    std::string maximum_text = "99";
    std::string seed_text = "42";

    std::string message = "Готово";
    bool input_error = false;

    void insert_value();
    void find_value();
    void erase_value();
    void generate_values();

    private:
        std::optional<int> read_value();
};
