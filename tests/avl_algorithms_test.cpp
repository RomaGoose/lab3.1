#include "avl_test_access.hpp"

#include <cstdlib>
#include <string>
#include <type_traits>
#include <vector>

TEST(avl_algorithms_test, set_map_merges_equivalent_results) {
    avl_set<int> tree;
    for (int key : {-2, 2, 3})
        tree.insert(key);

    auto result = tree.map([](int key) { return std::abs(key); });

    EXPECT_EQ(result.size(), 2u);
    EXPECT_TRUE(result.contains(2));
    EXPECT_TRUE(result.contains(3));
    EXPECT_TRUE(tree.contains(-2));
    avl_tree_test_access::check(result);
}

TEST(avl_algorithms_test, map_changes_value_type_and_preserves_shape) {
    avl_map<int, std::string, std::greater<int>> tree;
    tree.insert(2, "bb");
    tree.insert(1, "a");
    tree.insert(3, "ccc");
    tree.insert(4, "dddd");

    for (auto order : {traversal_order::root_left_right, traversal_order::root_right_left,
                       traversal_order::left_root_right, traversal_order::right_root_left,
                       traversal_order::left_right_root, traversal_order::right_left_root}) {
        std::vector<int> expected_keys;
        tree.traverse(order, [&](int key, const auto&) { expected_keys.push_back(key); });
        std::vector<std::size_t> callback_order;
        auto result = tree.map([&](const std::string& value) {
            callback_order.push_back(value.size());
            return value.size();
        }, order);
        static_assert(std::is_same_v<decltype(result),
            avl_map<int, std::size_t, std::greater<int>>>);

        std::vector<std::size_t> expected_lengths(expected_keys.begin(), expected_keys.end());
        EXPECT_EQ(callback_order, expected_lengths);
        std::vector<int> result_keys;
        result.traverse(order, [&](int key, std::size_t value) {
            EXPECT_EQ(value, static_cast<std::size_t>(key));
            result_keys.push_back(key);
        });
        EXPECT_EQ(result_keys, expected_keys);
        avl_tree_test_access::check(result);
    }
}

TEST(avl_algorithms_test, filter_receives_keys_in_a_set) {
    avl_set<int> tree;
    for (int key : {1, 2, 3})
        tree.insert(key);

    auto result = tree.filter([](int key) { return key > 1; });

    EXPECT_EQ(result.size(), 2u);
    EXPECT_FALSE(result.contains(1));
    EXPECT_TRUE(tree.contains(1));
}

TEST(avl_algorithms_test, filter_receives_key_and_value_in_a_map) {
    avl_map<int, std::string> tree;
    tree.insert(1, "Anna");
    tree.insert(2, "Anna");
    tree.insert(3, "Bob");

    auto result = tree.filter([](int key, const std::string& name) {
        return key > 1 && name == "Anna";
    });

    ASSERT_EQ(result.size(), 1u);
    ASSERT_TRUE(result.find(2));
    EXPECT_EQ(result.find(2)->get(), "Anna");
}

TEST(avl_algorithms_test, reduce_uses_keys_or_values_in_requested_order) {
    avl_set<int> keys;
    avl_map<int, std::string> names;
    for (int key : {2, 1, 3}) {
        keys.insert(key);
        names.insert(key, std::string(1, static_cast<char>('a' + key - 1)));
    }

    auto sequence = keys.reduce(std::string{}, [](std::string acc, int key) {
        return acc + std::to_string(key);
    });
    auto reverse = names.reduce(std::string{"seed:"},
        [](std::string acc, const std::string& name) { return acc + name; },
        traversal_order::right_root_left);

    EXPECT_EQ(sequence, "123");
    EXPECT_EQ(reverse, "seed:cba");
}

TEST(avl_algorithms_test, empty_reduce_returns_initial_value) {
    const avl_set<int> tree;
    int calls = 0;

    auto total = tree.reduce(42L, [&](long acc, int key) {
        ++calls;
        return acc + key;
    });

    EXPECT_EQ(total, 42L);
    EXPECT_EQ(calls, 0);
}
