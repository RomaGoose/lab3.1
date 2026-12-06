#include "avl_test_access.hpp"

#include <gtest/gtest.h>

#include <concepts>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

struct invalid_compare {
    void operator()(int, int) const {}
};

struct mutable_compare {
    bool operator()(int left, int right) { return left < right; }
};

template<class T, class Compare>
concept valid_tree = requires { typename avl_set<T, Compare>; };

template<class Tree, class T>
concept can_add_copy = requires(Tree& tree, const T& value) {
    tree.add(value);
};

static_assert(!valid_tree<int, invalid_compare>);
static_assert(!valid_tree<int, mutable_compare>);
static_assert(!std::is_copy_constructible_v<avl_set<std::unique_ptr<int>>>);
static_assert(!std::is_copy_assignable_v<avl_set<std::unique_ptr<int>>>);
static_assert(std::is_move_constructible_v<avl_set<std::unique_ptr<int>>>);
static_assert(std::is_move_assignable_v<avl_set<std::unique_ptr<int>>>);
static_assert(!can_add_copy<avl_set<std::unique_ptr<int>>, std::unique_ptr<int>>);

using avl_string_map = avl_map<int, std::string>;

static_assert(std::same_as<avl_string_map::key_type, int>);
static_assert(std::same_as<avl_string_map::mapped_type, std::string>);
static_assert(std::same_as<avl_string_map::value_type, std::pair<const int, std::string>>);

struct int_compare {
    bool descending;

    bool operator()(int left, int right) const {
        return descending ? left > right : left < right;
    }
};

struct configured_compare {
    bool descending;

    configured_compare() = delete;
    explicit configured_compare(bool descending) : descending(descending) {}

    bool operator()(int left, int right) const {
        return descending ? left > right : left < right;
    }
};

struct move_only_compare {
    move_only_compare() = default;
    move_only_compare(const move_only_compare&) = delete;
    move_only_compare(move_only_compare&&) = default;
    move_only_compare& operator=(move_only_compare&&) = default;

    bool operator()(int left, int right) const { return left < right; }
};

struct throwing_move_compare {
    throwing_move_compare() = default;
    throwing_move_compare(const throwing_move_compare&) = default;
    throwing_move_compare(throwing_move_compare&&) noexcept(false) {}

    bool operator()(int left, int right) const { return left < right; }
};

struct throwing_swap_compare {
    bool operator()(int left, int right) const { return left < right; }
    friend void swap(throwing_swap_compare&, throwing_swap_compare&) noexcept(false) {}
};

struct copy_only {
    int key;

    explicit copy_only(int key) : key(key) {}
    copy_only(const copy_only&) = default;
    copy_only(copy_only&&) = delete;
};

struct key_compare {
    bool operator()(const auto& left, const auto& right) const {
        return left.key < right.key;
    }
};

static_assert(!std::default_initializable<avl_set<int, configured_compare>>);
static_assert(std::constructible_from<
    avl_set<int, configured_compare>, configured_compare>);
static_assert(!std::is_copy_constructible_v<avl_set<int, move_only_compare>>);
static_assert(std::is_move_constructible_v<avl_set<int, move_only_compare>>);
static_assert(std::is_nothrow_move_constructible_v<avl_set<int>>);
static_assert(!std::is_nothrow_move_constructible_v<
    avl_set<int, throwing_move_compare>>);
static_assert(!std::is_copy_assignable_v<avl_set<int, throwing_swap_compare>>);
static_assert(!std::is_move_assignable_v<avl_set<int, throwing_swap_compare>>);
static_assert(std::is_move_constructible_v<avl_set<copy_only, key_compare>>);
static_assert(std::is_same_v<
    decltype(std::declval<const avl_set<int>&>().find(0)),
    std::optional<std::reference_wrapper<const std::monostate>>>);

TEST(avl_value_test, comparator_with_state) {
    avl_set<int, int_compare> tree(int_compare{true});
    for (int value : {2, 1, 3})
        tree.add(value);

    EXPECT_TRUE(tree.contains(1));
    EXPECT_TRUE(tree.contains(3));
    EXPECT_TRUE(tree.remove(2));
    EXPECT_FALSE(tree.contains(2));
}

TEST(avl_value_test, copy_is_independent) {
    avl_set<int, int_compare> original(int_compare{true});
    for (int value : {2, 1, 3})
        original.add(value);

    avl_set<int, int_compare> copy(original);
    original.remove(1);
    copy.add(4);

    EXPECT_TRUE(copy.contains(1));
    EXPECT_FALSE(original.contains(4));
    EXPECT_TRUE(copy.contains(2));
    EXPECT_TRUE(copy.contains(3));
    EXPECT_EQ(copy.size(), 4u);
    avl_tree_test_access::check(original);
    avl_tree_test_access::check(copy);
}

TEST(avl_value_test, assignment_copies_comparator) {
    avl_set<int, int_compare> source(int_compare{true});
    avl_set<int, int_compare> target(int_compare{false});
    for (int value : {2, 1, 3})
        source.add(value);
    target.add(99);

    target = source;

    EXPECT_FALSE(target.contains(99));
    for (int value : {1, 2, 3})
        EXPECT_TRUE(target.contains(value));
    EXPECT_EQ(target.size(), 3u);
    source.remove(1);
    EXPECT_TRUE(target.contains(1));
}

TEST(avl_value_test, move_preserves_nodes_and_empties_source) {
    avl_set<int, int_compare> source(int_compare{true});
    for (int value : {2, 1, 3})
        source.add(value);
    auto found = source.find(2);
    ASSERT_TRUE(found);
    const std::monostate* address = &found->get();

    avl_set<int, int_compare> moved(std::move(source));

    EXPECT_TRUE(source.empty());
    EXPECT_EQ(source.size(), 0u);
    auto result = moved.find(2);
    ASSERT_TRUE(result);
    EXPECT_EQ(&result->get(), address);
    EXPECT_TRUE(moved.contains(1));
    EXPECT_TRUE(moved.contains(3));
    source.add(7);
    EXPECT_TRUE(source.contains(7));
}

TEST(avl_value_test, empty_copy_and_move) {
    avl_set<int> source;
    avl_set<int> copy(source);
    avl_set<int> moved(std::move(source));

    EXPECT_TRUE(copy.empty());
    EXPECT_TRUE(moved.empty());
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(copy.size(), 0u);
    EXPECT_EQ(moved.size(), 0u);
}

TEST(avl_value_test, self_assignment) {
    avl_set<int> tree;
    for (int value : {2, 1, 3})
        tree.add(value);

    auto& self = tree;
    tree = self;
    tree = std::move(self);

    std::vector<int> values;
    tree.traverse(traversal_order::left_root_right,
        [&](const int& value, const auto&) { values.push_back(value); });
    EXPECT_EQ(values, (std::vector<int>{1, 2, 3}));
    EXPECT_EQ(tree.size(), 3u);
    avl_tree_test_access::check(tree);
}

TEST(avl_value_test, move_assignment_preserves_nodes) {
    avl_set<int, int_compare> source(int_compare{true});
    avl_set<int, int_compare> target(int_compare{false});
    for (int value : {2, 1, 3})
        source.add(value);
    target.add(99);
    auto found = source.find(2);
    ASSERT_TRUE(found);
    const std::monostate* address = &found->get();

    target = std::move(source);

    EXPECT_TRUE(source.empty());
    auto result = target.find(2);
    ASSERT_TRUE(result);
    EXPECT_EQ(&result->get(), address);
    EXPECT_FALSE(target.contains(99));
    avl_tree_test_access::check(target);
}

TEST(avl_value_test, swap_keeps_comparator_with_nodes) {
    avl_set<int, int_compare> left(int_compare{false});
    avl_set<int, int_compare> right(int_compare{true});
    for (int value : {1, 2, 3})
        left.add(value);
    for (int value : {4, 5})
        right.add(value);

    swap(left, right);

    EXPECT_EQ(left.size(), 2u);
    EXPECT_EQ(right.size(), 3u);
    avl_tree_test_access::check(left);
    avl_tree_test_access::check(right);
}

TEST(avl_value_test, move_tree_without_moving_elements) {
    avl_set<copy_only, key_compare> source;
    const copy_only value(7);
    source.add(value);

    avl_set<copy_only, key_compare> moved(std::move(source));

    EXPECT_TRUE(source.empty());
    EXPECT_TRUE(moved.contains(value));
    avl_tree_test_access::check(moved);
}

TEST(avl_value_test, comparator_without_default_constructor) {
    avl_set<int, configured_compare> configured(configured_compare{true});
    for (int value : {1, 2, 3})
        configured.add(value);
    avl_tree_test_access::check(configured);
}

TEST(avl_value_test, move_only_comparator) {
    avl_set<int, move_only_compare> source;
    source.add(7);
    avl_set<int, move_only_compare> moved(std::move(source));
    avl_set<int, move_only_compare> target;
    target = std::move(moved);

    EXPECT_TRUE(source.empty());
    EXPECT_TRUE(moved.empty());
    EXPECT_TRUE(target.contains(7));
}

TEST(avl_value_test, strings) {
    avl_set<std::string> words;
    for (const char* word : {"pear", "apple", "plum"})
        words.add(word);
    std::vector<std::string> values;
    words.traverse(traversal_order::left_root_right,
        [&](const std::string& word, const auto&) { values.push_back(word); });
    EXPECT_EQ(values, (std::vector<std::string>{"apple", "pear", "plum"}));
    avl_tree_test_access::check(words);
}

TEST(avl_value_test, real_numbers) {
    avl_set<double> numbers;
    for (double value : {1.5, -2.5, 0.0})
        numbers.add(value);
    EXPECT_TRUE(numbers.contains(-2.5));
    EXPECT_TRUE(numbers.remove(1.5));
    avl_tree_test_access::check(numbers);
}

struct const_compare {
    bool operator()(const int& left, const int& right) const {
        return left < right;
    }

    bool operator()(const int&, const int&) = delete;
    bool operator()(int&, int&) const = delete;
};

TEST(avl_value_test, comparator_and_arguments_are_const) {
    avl_set<int, const_compare> tree;
    for (int value : {2, 1, 3})
        tree.add(value);

    EXPECT_TRUE(tree.contains(1));
    EXPECT_TRUE(tree.remove(2));
    avl_tree_test_access::check(tree);
}

struct record {
    std::string name;
    std::vector<int> entries;
};

TEST(avl_value_test, try_emplace_creates_value_from_arguments) {

    avl_map<int, std::string> tree;
    const int key = 7;

    auto [value, inserted] = tree.try_emplace(key, 3, 'a');

    EXPECT_TRUE(inserted);
    EXPECT_EQ(value, "aaa");
    EXPECT_EQ(tree.size(), 1u);
}

TEST(avl_value_test, try_emplace_returns_mutable_reference_after_rotation) {

    avl_map<int, int> tree;
    tree.add(3, 30);
    tree.add(1, 10);

    tree.try_emplace(2, 20).first = 25;

    auto found = tree.find(2);
    ASSERT_TRUE(found);
    EXPECT_EQ(found->get(), 25);
}

struct counted_value {
    explicit counted_value(int& constructions) {

        ++constructions;
    }

    counted_value(const counted_value&) = delete;
    counted_value(counted_value&&) = delete;
};

TEST(avl_value_test, try_emplace_reuses_existing_value_without_constructing) {

    int constructions = 0;
    avl_map<int, counted_value> tree;
    auto& existing = tree.try_emplace(7, constructions).first;

    auto [value, inserted] = tree.try_emplace(7, constructions);

    EXPECT_FALSE(inserted);
    EXPECT_EQ(&value, &existing);
    EXPECT_EQ(constructions, 1);
}

TEST(avl_value_test, at_returns_mutable_reference) {

    avl_map<int, std::string> tree;
    auto& stored = tree.try_emplace(7, "original").first;

    static_assert(std::same_as<decltype(tree.at(7)), std::string&>);
    tree.at(7) = "updated";

    EXPECT_EQ(stored, "updated");
}

TEST(avl_value_test, at_returns_const_reference) {

    avl_map<int, std::string> tree;
    const auto& stored = tree.try_emplace(7, "original").first;
    const auto& view = tree;

    static_assert(std::same_as<decltype(view.at(7)), const std::string&>);
    EXPECT_EQ(&view.at(7), &stored);
}

TEST(avl_value_test, at_throws_for_missing_key_without_growing_map) {

    avl_map<int, std::string> tree;
    tree.try_emplace(7, "original");
    const auto size = tree.size();

    EXPECT_THROW(tree.at(2), std::out_of_range);
    EXPECT_EQ(tree.size(), size);
}

TEST(avl_value_test, const_at_throws_for_missing_key_without_growing_map) {

    avl_map<int, std::string> tree;
    tree.try_emplace(7, "original");
    const auto& view = tree;
    const auto size = view.size();

    EXPECT_THROW(view.at(2), std::out_of_range);
    EXPECT_EQ(view.size(), size);
}

TEST(avl_value_test, add_rejects_duplicate_and_preserves_value) {

    avl_map<int, std::string> tree;
    const int key = 7;
    const std::string original = "original";

    EXPECT_TRUE(tree.add(key, original));
    EXPECT_FALSE(tree.add(7, "replacement"));
    EXPECT_EQ(tree.at(key), original);
}

TEST(avl_value_test, remove_reports_whether_key_was_removed) {

    avl_map<int, std::string> tree;
    tree.try_emplace(7, "original");

    EXPECT_TRUE(tree.remove(7));
    EXPECT_FALSE(tree.remove(7));
}

TEST(avl_value_test, compare_records_by_key) {
    avl_map<int, record> tree;
    tree.add(2, record{"first", {10, 20}});
    tree.add(1, record{"left", {30}});
    tree.add(3, record{"right", {40}});

    EXPECT_FALSE(tree.add(2, record{"replacement", {99}}));
    auto found = tree.find(2);
    ASSERT_TRUE(found);
    EXPECT_EQ(found->get().name, "first");
    EXPECT_EQ(found->get().entries, (std::vector<int>{10, 20}));
    found->get().name = "updated";
    const auto& view = tree;
    auto updated = view.find(2);
    ASSERT_TRUE(updated);
    static_assert(std::is_same_v<decltype(updated->get()), const record&>);
    EXPECT_EQ(updated->get().name, "updated");
    EXPECT_TRUE(tree.remove(2));
    avl_tree_test_access::check(tree);
}

struct pointer_compare {
    bool operator()(const std::unique_ptr<int>& left,
        const std::unique_ptr<int>& right) const {
        return *left < *right;
    }
};

TEST(avl_value_test, move_only_elements) {
    avl_set<std::unique_ptr<int>, pointer_compare> tree;
    auto value = std::make_unique<int>(2);
    tree.add(std::move(value));
    tree.add(std::make_unique<int>(1));
    tree.add(std::make_unique<int>(3));

    EXPECT_EQ(value, nullptr);
    auto duplicate = std::make_unique<int>(2);
    EXPECT_FALSE(tree.add(std::move(duplicate)));
    ASSERT_NE(duplicate, nullptr);
    EXPECT_EQ(*duplicate, 2);
    auto found = tree.find(std::make_unique<int>(2));
    ASSERT_TRUE(found);
    EXPECT_TRUE(tree.remove(std::make_unique<int>(2)));
    avl_tree_test_access::check(tree);
}

struct checked_value {
    static inline int alive = 0;
    static inline int copies_left = -1;
    int key;

    explicit checked_value(int key) : key(key) { ++alive; }

    checked_value(const checked_value& other) : key(other.key) {
        if (copies_left == 0) throw std::runtime_error("copy failed");
        if (copies_left > 0) --copies_left;
        ++alive;
    }

    checked_value(checked_value&& other) noexcept
        : key(std::exchange(other.key, -1)) { ++alive; }

    ~checked_value() { --alive; }
};

TEST(avl_value_test, insertion_copy_failure_keeps_tree) {
    avl_set<checked_value, key_compare> tree;
    for (int value : {2, 1, 3})
        tree.add(checked_value(value));
    const checked_value value(4);
    int alive = checked_value::alive;

    checked_value::copies_left = 0;
    EXPECT_THROW(tree.add(value), std::runtime_error);
    checked_value::copies_left = -1;

    EXPECT_EQ(checked_value::alive, alive);
    EXPECT_EQ(tree.size(), 3u);
    EXPECT_FALSE(tree.contains(value));
    avl_tree_test_access::check(tree);
}

TEST(avl_value_test, failed_copy_assignment_keeps_both_trees) {
    avl_set<checked_value, key_compare> source;
    avl_set<checked_value, key_compare> target;
    for (int value : {2, 1, 3})
        source.add(checked_value(value));
    target.add(checked_value(99));
    int alive = checked_value::alive;

    for (int limit : {0, 1, 2}) {
        SCOPED_TRACE(limit);
        checked_value::copies_left = limit;
        EXPECT_THROW(target = source, std::runtime_error);
        checked_value::copies_left = -1;

        EXPECT_EQ(checked_value::alive, alive);
        EXPECT_EQ(target.size(), 1u);
        EXPECT_TRUE(target.contains(checked_value(99)));
        EXPECT_EQ(source.size(), 3u);
        avl_tree_test_access::check(source);
        avl_tree_test_access::check(target);
    }
}

TEST(avl_value_test, destruction_and_erasure_release_values) {
    EXPECT_EQ(checked_value::alive, 0);
    {
        avl_set<checked_value, key_compare> tree;
        for (int value : {2, 1, 3})
            tree.add(checked_value(value));
        EXPECT_EQ(checked_value::alive, 3);
        tree.remove(checked_value(2));
        EXPECT_EQ(checked_value::alive, 2);
    }
    EXPECT_EQ(checked_value::alive, 0);
}

struct controlled_compare {
    std::shared_ptr<int> remaining;

    bool operator()(int left, int right) const {
        if (*remaining == 0) throw std::runtime_error("comparison failed");
        if (*remaining > 0) --*remaining;
        return left < right;
    }
};

TEST(avl_value_test, comparison_failure_keeps_tree) {
    auto remaining = std::make_shared<int>(-1);
    avl_set<int, controlled_compare> tree(controlled_compare{remaining});
    for (int value : {4, 2, 6, 1, 3, 5, 7})
        tree.add(value);

    for (int operation = 0; operation < 4; ++operation) {
        for (int limit = 0; limit < 6; ++limit) {
            SCOPED_TRACE(operation);
            SCOPED_TRACE(limit);
            *remaining = limit;
            switch (operation) {
                case 0:
                    EXPECT_THROW(tree.add(8), std::runtime_error);
                    break;
                case 1:
                    EXPECT_THROW(tree.remove(7), std::runtime_error);
                    break;
                case 2:
                    EXPECT_THROW(tree.find(7), std::runtime_error);
                    break;
                case 3:
                    EXPECT_THROW(tree.contains(7), std::runtime_error);
                    break;
            }
            *remaining = -1;

            std::vector<int> values;
            tree.traverse(traversal_order::left_root_right,
                [&](const int& value, const auto&) { values.push_back(value); });
            EXPECT_EQ(values, (std::vector<int>{1, 2, 3, 4, 5, 6, 7}));
            EXPECT_EQ(tree.size(), 7u);
            avl_tree_test_access::check(tree);
        }
    }
}
