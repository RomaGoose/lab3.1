#include "print_tree.hpp"
#include "avl_tree.hpp"

#include <gtest/gtest.h>

#include <array>
#include <functional>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <type_traits>
#include <vector>

namespace {

template<class Tree>
std::vector<int> keys_from(const Tree& tree, int lower) {

    std::vector<int> keys;
    tree.traverse_from(lower, [&](int key, const auto&) {
        keys.push_back(key);
        return true;
    });

    return keys;
}

class avl_traverse_from_test : public testing::Test {
    protected:
        avl_set<int> tree;

        avl_traverse_from_test() {

            for (int key : {10, 20, 30, 40, 50, 60, 70}) {
                tree.insert(key);
            }
        }
};

}

TEST_F(avl_traverse_from_test, includes_exact_match_after_rotations) {

    EXPECT_EQ(keys_from(tree, 40), (std::vector<int>{40, 50, 60, 70}));
}

TEST_F(avl_traverse_from_test, starts_between_adjacent_keys) {

    EXPECT_EQ(keys_from(tree, 35), (std::vector<int>{40, 50, 60, 70}));
}

TEST_F(avl_traverse_from_test, starts_below_minimum) {

    EXPECT_EQ(keys_from(tree, 5), (std::vector<int>{10, 20, 30, 40, 50, 60, 70}));
}

TEST_F(avl_traverse_from_test, starts_above_maximum) {

    EXPECT_TRUE(keys_from(tree, 75).empty());
}

TEST_F(avl_traverse_from_test, stops_in_left_subtree) {

    std::vector<int> visited;
    tree.traverse_from(10, [&](int key, const auto&) {
        visited.push_back(key);
        return false;
    });

    EXPECT_EQ(visited, (std::vector<int>{10}));
}

TEST(avl_traverse_from_edge_test, empty_tree) {

    const avl_set<int> tree;

    EXPECT_TRUE(keys_from(tree, 10).empty());
}

TEST(avl_traverse_from_edge_test, uses_reverse_comparator) {

    avl_set<int, std::greater<int>> tree;
    for (int key : {10, 20, 30, 40}) {
        tree.insert(key);
    }

    EXPECT_EQ(keys_from(tree, 35), (std::vector<int>{30, 20, 10}));
}

TEST(avl_traverse_from_edge_test, reaches_near_maximum_with_logarithmic_comparisons) {

    int comparisons = 0;
    auto compare = [&](int left, int right) {
        ++comparisons;
        return left < right;
    };
    avl_set<int, decltype(compare)> tree(compare);
    for (int key = 1; key <= 4095; ++key) {
        tree.insert(key);
    }

    comparisons = 0;
    tree.traverse_from(4094, [](int, const auto&) { return true; });

    EXPECT_LE(comparisons, 24);
}

TEST(avl_traverse_from_edge_test, passes_map_entry_by_const_reference) {

    avl_map<int, std::unique_ptr<int>> tree;
    tree.insert(10, std::make_unique<int>(42));

    std::vector<int> values;
    tree.traverse_from(10, [&](auto& key, auto& value) {
        static_assert(std::is_same_v<decltype(key), const int&>);
        static_assert(std::is_same_v<decltype(value), const std::unique_ptr<int>&>);
        values.push_back(*value);
        return true;
    });

    EXPECT_EQ(values, (std::vector<int>{42}));
}

TEST(avl_print_test, empty_tree) {
    const avl_set<int> tree;
    std::ostringstream output;
    int calls = 0;
    print_tree(tree, output, [&](std::ostream& stream, const int& value, const auto&) {
        ++calls;
        stream << value;
    });

    EXPECT_EQ(output.str(), "(пусто)\n");
    EXPECT_EQ(calls, 0);
}

TEST(avl_print_test, single_node) {
    avl_set<int> tree;
    tree.insert(42);
    std::ostringstream output;
    print_tree(tree, output, [](std::ostream& stream, const int& value, const auto&) {
        stream << value;
    });

    EXPECT_EQ(output.str(), "42\n");
}

TEST(avl_print_test, both_children_and_indentation) {
    avl_set<int> tree;
    for (int value : {4, 2, 6, 1, 3, 5, 7})
        tree.insert(value);
    std::ostringstream output;
    print_tree(tree, output, [](std::ostream& stream, const int& value, const auto&) {
        stream << value;
    });

    EXPECT_EQ(output.str(),
        "4\n"
        "├── L: 2\n"
        "│   ├── L: 1\n"
        "│   └── R: 3\n"
        "└── R: 6\n"
        "    ├── L: 5\n"
        "    └── R: 7\n");
}

TEST(avl_print_test, single_child_keeps_side_label) {
    for (int child : {1, 3}) {
        SCOPED_TRACE(child);
        avl_set<int> tree;
        tree.insert(2);
        tree.insert(child);
        std::ostringstream output;
        print_tree(tree, output, [](std::ostream& stream, const int& value, const auto&) {
            stream << value;
        });

        EXPECT_EQ(output.str(), child == 1 ? "2\n└── L: 1\n" : "2\n└── R: 3\n");
    }
}

TEST(avl_print_test, custom_formatter_without_copying) {
    struct item {
        int key;
        std::unique_ptr<int> payload;
    };
    auto compare = [](const item& left, const item& right) {
        return left.key < right.key;
    };
    avl_set<item, decltype(compare)> tree(compare);
    tree.insert(item{2, std::make_unique<int>(20)});
    tree.insert(item{1, std::make_unique<int>(10)});

    auto formatter = [count = std::make_unique<int>(0)](
        std::ostream& stream, auto& value, const auto&
    ) mutable {
        static_assert(std::is_same_v<decltype(value), const item&>);
        stream << ++*count << ": " << value.key << " [" << *value.payload << "]";
    };
    std::ostringstream output;
    const auto& view = tree;
    print_tree(view, output, formatter);

    EXPECT_EQ(output.str(), "1: 2 [20]\n└── L: 2: 1 [10]\n");
}

TEST(avl_print_test, formatter_exception_keeps_tree) {
    avl_set<int> tree;
    for (int value : {2, 1, 3})
        tree.insert(value);

    int calls = 0;
    auto formatter = [&](std::ostream& stream, const int& value, const auto&) {
        if (++calls == 2) throw std::runtime_error("formatter failed");
        stream << value;
    };
    std::ostringstream partial;
    EXPECT_THROW(print_tree(tree, partial, formatter), std::runtime_error);
    EXPECT_EQ(calls, 2);

    std::ostringstream output;
    print_tree(tree, output, [](std::ostream& stream, const int& value, const auto&) {
        stream << value;
    });
    EXPECT_EQ(output.str(), "2\n├── L: 1\n└── R: 3\n");
}

TEST(avl_traversal_test, all_orders) {
    avl_set<int> tree;
    for (int value : {4, 2, 6, 1, 3, 5, 7})
        tree.insert(value);

    const std::vector<std::pair<traversal_order, std::vector<int>>> cases = {
        {traversal_order::root_left_right, {4, 2, 1, 3, 6, 5, 7}},
        {traversal_order::root_right_left, {4, 6, 7, 5, 2, 3, 1}},
        {traversal_order::left_right_root, {1, 3, 2, 5, 7, 6, 4}},
        {traversal_order::left_root_right, {1, 2, 3, 4, 5, 6, 7}},
        {traversal_order::right_left_root, {7, 5, 6, 3, 1, 2, 4}},
        {traversal_order::right_root_left, {7, 6, 5, 4, 3, 2, 1}}
    };

    const auto& view = tree;
    for (const auto& [order, expected] : cases) {
        SCOPED_TRACE(static_cast<int>(order));
        std::vector<int> values;
        view.traverse(order, [&](const int& value, const auto&) { values.push_back(value); });
        EXPECT_EQ(values, expected);
    }
}

TEST(avl_traversal_test, empty_and_single_element) {
    const std::array orders = {
        traversal_order::root_left_right, traversal_order::root_right_left,
        traversal_order::left_right_root, traversal_order::left_root_right,
        traversal_order::right_left_root, traversal_order::right_root_left
    };

    avl_set<int> tree;
    for (auto order : orders) {
        int calls = 0;
        tree.traverse(order, [&](const int&, const auto&) { ++calls; });
        EXPECT_EQ(calls, 0);
    }

    tree.insert(42);
    for (auto order : orders) {
        std::vector<int> values;
        tree.traverse(order, [&](const int& value, const auto&) { values.push_back(value); });
        EXPECT_EQ(values, (std::vector<int>{42}));
    }
}

TEST(avl_traversal_test, invalid_order) {
    avl_set<int> tree;
    int calls = 0;
    auto visitor = [&](const int&, const auto&) { ++calls; };

    EXPECT_THROW(tree.traverse(static_cast<traversal_order>(-1), visitor),
        std::invalid_argument);
    tree.insert(1);
    EXPECT_THROW(tree.traverse(static_cast<traversal_order>(6), visitor),
        std::invalid_argument);
    EXPECT_EQ(calls, 0);
}

TEST(avl_traversal_test, move_only_visitor_receives_const_reference) {
    avl_set<int> tree;
    for (int value : {2, 1, 3})
        tree.insert(value);

    int sum = 0;
    auto visitor = [scale = std::make_unique<int>(2), &sum](auto& value, const auto&) {
        static_assert(std::is_same_v<decltype(value), const int&>);
        sum += value * *scale;
    };

    tree.traverse(traversal_order::left_root_right, visitor);
    EXPECT_EQ(sum, 12);
}

TEST(avl_traversal_test, visitor_exception_stops_traversal) {
    avl_set<int> tree;
    for (int value : {2, 1, 3})
        tree.insert(value);

    int calls = 0;
    auto visitor = [&](const int&, const auto&) {
        if (++calls == 2) throw std::runtime_error("visitor failed");
    };

    EXPECT_THROW(tree.traverse(traversal_order::left_root_right, visitor),
        std::runtime_error);
    EXPECT_EQ(calls, 2);
    std::vector<int> values;
    tree.traverse(traversal_order::left_root_right,
        [&](const int& value, const auto&) { values.push_back(value); });
    EXPECT_EQ(values, (std::vector<int>{1, 2, 3}));
}
