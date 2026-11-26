#pragma once

#include "avl_tree.hpp"
#include "tree_list.hpp"

#include <optional>
#include <string>

struct console_state {
    tree_list<avl_set<int>> numbers;
    tree_list<avl_map<int, std::string>> records;
    int selected_mode = 0;
    int selected_order = 3;

    std::string number;
    std::string name;
    std::string threshold;
    std::string count_text = "10";
    std::string minimum_text = "-99";
    std::string maximum_text = "99";
    std::string seed_text = "42";

    std::string message = "Готово";
    bool input_error = false;

    void insert_value();
    void find_value();
    void erase_value();
    void erase_tree();
    void generate_values();

    void map_tree();
    void increment_keys();
    void filter_tree();
    void reduce_tree();
    traversal_order selected_traversal_order() const;

    private:
        std::optional<int> read_value();
};
