#pragma once

#include "avl_concepts.hpp"

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <ostream>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <variant>

struct avl_tree_test_access;

enum class traversal_order {
    root_left_right,
    root_right_left,
    left_right_root,
    left_root_right,
    right_left_root,
    right_root_left
};

namespace avl_detail {

template<class Key, class Value>
struct dictionary_types {
    using key_type = Key;
    using value_type = Key;
};

template<class Key, class Value>
    requires (!keys_only<Value>)
struct dictionary_types<Key, Value> {
    using key_type = Key;
    using mapped_type = Value;
    using value_type = std::pair<const Key, Value>;
};

}

template<class Key, class Value = std::monostate, avl_compare<Key> Compare = std::less<Key>>
class avl_tree : public avl_detail::dictionary_types<Key, Value> {
    private:
        struct node {
            const Key key;
            Value value;
            int height = 1;
            std::unique_ptr<node> left;
            std::unique_ptr<node> right;

            template<class K, class... Args>
            node(K&& key, Args&&... args);
        };

        static constexpr bool keys_only = avl_detail::keys_only<Value>;
        static constexpr bool copyable_tree = avl_detail::copy_from_const<Key, Value, Compare>;
        using element_type = std::conditional_t<keys_only, Key, Value>;

        struct traversal_layout {
            int root_position;
            bool reverse;
        };

        static constexpr std::array<traversal_layout, 6> traversal_layouts = {{
            {0, false},
            {0, true},
            {2, false},
            {1, false},
            {2, true},
            {1, true}
        }};

        Compare compare{};
        std::unique_ptr<node> root;
        std::size_t size_ = 0;
        
    public:
        avl_tree() requires std::default_initializable<Compare> = default;
        
        explicit avl_tree(const Compare& compare)
            requires std::constructible_from<Compare, const Compare&>;

        explicit avl_tree(Compare&& compare)
            requires std::constructible_from<Compare, Compare&&>;
            
        avl_tree(const avl_tree& other) requires (copyable_tree);
                     
        avl_tree(avl_tree&& other)
            noexcept(std::is_nothrow_move_constructible_v<Compare>)
            requires std::constructible_from<Compare, Compare&&>;
            
        ~avl_tree() = default;

        avl_tree& operator=(avl_tree other) noexcept
            requires std::is_nothrow_swappable_v<Compare>;
            
        void swap(avl_tree& other) noexcept
            requires std::is_nothrow_swappable_v<Compare>;

        std::size_t size() const noexcept;
        bool empty() const noexcept;
        std::optional<std::reference_wrapper<Value>> find(const Key& key);
        std::optional<std::reference_wrapper<const Value>> find(const Key& key) const;
        Value& at(const Key& key) requires (!keys_only);
        const Value& at(const Key& key) const requires (!keys_only);
        bool contains(const Key& value) const;

        bool add(const Key& key)
            requires keys_only && avl_detail::copy_from_const<Key>;
        bool add(Key&& key)
            requires keys_only && std::constructible_from<Key, Key&&>;

        template<class V>
            requires avl_detail::copy_from_const<Key> &&
                     std::constructible_from<Value, V&&>
        bool add(const Key& key, V&& value);

        template<class V>
            requires std::constructible_from<Key, Key&&> &&
                     std::constructible_from<Value, V&&>
        bool add(Key&& key, V&& value);

        template<class... Args>
            requires avl_detail::copy_from_const<Key> &&
                     std::constructible_from<Value, Args&&...>
        std::pair<Value&, bool> try_emplace(const Key& key, Args&&... args);

        template<class... Args>
            requires std::constructible_from<Key, Key&&> &&
                     std::constructible_from<Value, Args&&...>
        std::pair<Value&, bool> try_emplace(Key&& key, Args&&... args);

        bool remove(const Key& key);

        template<class Visitor>
            requires std::invocable<Visitor&, const Key&, const Value&>
        void traverse(traversal_order order, Visitor&& visitor) const;

        template<class Visitor>
            requires std::is_invocable_r_v<bool, Visitor&, const Key&, const Value&>
        void traverse_from(const Key& lower, Visitor&& visitor) const;

        template<class Function>
        auto map(
            Function&& function, traversal_order order = traversal_order::left_root_right
        ) const -> avl_tree
            requires keys_only && avl_detail::copy_from_const<Compare> &&
                     avl_detail::key_mapper<Function, Key>;

        template<class Function>
        auto map(
            Function&& function, traversal_order order = traversal_order::left_root_right
        ) const
            requires (!keys_only) && avl_detail::copy_from_const<Key, Compare> &&
                     avl_detail::value_mapper<Function, Value>;

        template<class Predicate>
        auto filter(
            Predicate&& predicate, traversal_order order = traversal_order::left_root_right
        ) const -> avl_tree
            requires copyable_tree && avl_detail::tree_predicate<Predicate, Key, Value>;

        template<class Accumulator, class Function>
        Accumulator reduce(
            Accumulator initial, Function&& function,
            traversal_order order = traversal_order::left_root_right
        ) const requires avl_detail::reducer<Function, Accumulator, element_type>;

    private:
        bool compare_values(const Key& left, const Key& right) const;

        node* find_node(const Key& key) const;

        template<class K, class... Args>
        std::pair<Value&, bool> try_emplace_node(
            std::unique_ptr<node>& current, K&& key, Args&&... args
        );

        bool erase_node(std::unique_ptr<node>& current, const Key& value);
        
        static int height(const std::unique_ptr<node>& current) noexcept;
        static int balance_factor(const std::unique_ptr<node>& current) noexcept;
        static void update_height(node& current) noexcept;

        static void rotate_left(std::unique_ptr<node>& current) noexcept;
        static void rotate_right(std::unique_ptr<node>& current) noexcept;
        static void balance(std::unique_ptr<node>& current) noexcept;

        static std::unique_ptr<node> detach_min(std::unique_ptr<node>& current) noexcept;

        static std::unique_ptr<node> clone(const node* current);

        static constexpr traversal_layout layout_for(traversal_order order);

        template<class MappedTree, class Function>
        static auto map_values_node(
            const node* current, Function& function, traversal_layout layout
        ) -> std::unique_ptr<typename MappedTree::node>;

        template<class Visitor>
        static void traverse_node(
            const node* current, Visitor& visitor, traversal_layout layout
        );

        template<class Visitor>
        bool traverse_from_node(const node* current, const Key& lower, Visitor& visitor) const;

        template<class K, class V, avl_compare<K> C, class Formatter>
            requires std::invocable<Formatter&, std::ostream&, const K&, const V&>
        friend void print_tree(
            const avl_tree<K, V, C>& tree, std::ostream& stream, Formatter&& formatter
        );

        template<class K, class V, avl_compare<K> C>
        friend class avl_tree;

        friend struct avl_tree_test_access;
};

template<class Key, class Compare = std::less<Key>>
using avl_set = avl_tree<Key, std::monostate, Compare>;

template<class Key, class Value, class Compare = std::less<Key>>
using avl_map = avl_tree<Key, Value, Compare>;

template<class Key, class Value, avl_compare<Key> Compare>
template<class K, class... Args>
avl_tree<Key, Value, Compare>::node::node(K&& key, Args&&... args)
    : key(std::forward<K>(key)), value(std::forward<Args>(args)...) {}

template<class Key, class Value, avl_compare<Key> Compare>
avl_tree<Key, Value, Compare>::avl_tree(const Compare& compare)
    requires std::constructible_from<Compare, const Compare&>
    : compare(compare) {}

template<class Key, class Value, avl_compare<Key> Compare>
avl_tree<Key, Value, Compare>::avl_tree(Compare&& compare)
    requires std::constructible_from<Compare, Compare&&>
    : compare(std::move(compare)) {}

template<class Key, class Value, avl_compare<Key> Compare>
avl_tree<Key, Value, Compare>::avl_tree(const avl_tree& other)
    requires (copyable_tree)
    : compare(other.compare), root(clone(other.root.get())), size_(other.size_) {}

template<class Key, class Value, avl_compare<Key> Compare>
avl_tree<Key, Value, Compare>::avl_tree(avl_tree&& other)
    noexcept(std::is_nothrow_move_constructible_v<Compare>)
    requires std::constructible_from<Compare, Compare&&>
    : compare(std::move(other.compare)), root(std::move(other.root)),
      size_(std::exchange(other.size_, 0)) {}

template<class Key, class Value, avl_compare<Key> Compare>
avl_tree<Key, Value, Compare>& avl_tree<Key, Value, Compare>::operator=(avl_tree other) noexcept
    requires std::is_nothrow_swappable_v<Compare> {
    swap(other);
    return *this;
}

template<class Key, class Value, avl_compare<Key> Compare>
void avl_tree<Key, Value, Compare>::swap(avl_tree& other) noexcept
    requires std::is_nothrow_swappable_v<Compare> {
    using std::swap;
    swap(compare, other.compare);
    swap(root, other.root);
    swap(size_, other.size_);
}

template<class Key, class Value, avl_compare<Key> Compare>
void swap(avl_tree<Key, Value, Compare>& left, avl_tree<Key, Value, Compare>& right) noexcept
    requires std::is_nothrow_swappable_v<Compare> {
    left.swap(right);
}

template<class Key, class Value, avl_compare<Key> Compare>
std::unique_ptr<typename avl_tree<Key, Value, Compare>::node>
avl_tree<Key, Value, Compare>::clone(const node* current) {
    if (!current) return nullptr;

    auto result = std::make_unique<node>(current->key, current->value);
    result->height = current->height;
    result->left = clone(current->left.get());
    result->right = clone(current->right.get());
    return result;
}

template<class Key, class Value, avl_compare<Key> Compare>
bool avl_tree<Key, Value, Compare>::compare_values(const Key& left, const Key& right) const {
    return std::invoke(compare, left, right);
}

template<class Key, class Value, avl_compare<Key> Compare>
std::size_t avl_tree<Key, Value, Compare>::size() const noexcept {
    return size_;
}

template<class Key, class Value, avl_compare<Key> Compare>
bool avl_tree<Key, Value, Compare>::empty() const noexcept {
    return size_ == 0;
}

template<class Key, class Value, avl_compare<Key> Compare>
auto avl_tree<Key, Value, Compare>::find_node(const Key& key) const -> node* {
    auto* current = root.get();
    while (current) {
        if (compare_values(key, current->key))
            current = current->left.get();
        else if (compare_values(current->key, key))
            current = current->right.get();
        else
            return current;
    }
    return nullptr;
}

template<class Key, class Value, avl_compare<Key> Compare>
std::optional<std::reference_wrapper<Value>>
avl_tree<Key, Value, Compare>::find(const Key& key) {
    if (auto* found = find_node(key)) return std::ref(found->value);
    return std::nullopt;
}

template<class Key, class Value, avl_compare<Key> Compare>
std::optional<std::reference_wrapper<const Value>>
avl_tree<Key, Value, Compare>::find(const Key& key) const {
    if (const auto* found = find_node(key)) return std::cref(found->value);
    return std::nullopt;
}

template<class Key, class Value, avl_compare<Key> Compare>
Value& avl_tree<Key, Value, Compare>::at(const Key& key) requires (!keys_only) {
    if (auto* found = find_node(key)) return found->value;

    throw std::out_of_range("AVL key not found");
}

template<class Key, class Value, avl_compare<Key> Compare>
const Value& avl_tree<Key, Value, Compare>::at(const Key& key) const requires (!keys_only) {
    if (const auto* found = find_node(key)) return found->value;

    throw std::out_of_range("AVL key not found");
}

template<class Key, class Value, avl_compare<Key> Compare>
bool avl_tree<Key, Value, Compare>::contains(const Key& key) const {
    return find_node(key) != nullptr;
}

template<class Key, class Value, avl_compare<Key> Compare>
bool avl_tree<Key, Value, Compare>::add(const Key& key)
    requires keys_only && avl_detail::copy_from_const<Key> {

    return add(key, std::monostate{});
}

template<class Key, class Value, avl_compare<Key> Compare>
bool avl_tree<Key, Value, Compare>::add(Key&& key)
    requires keys_only && std::constructible_from<Key, Key&&> {

    return add(std::move(key), std::monostate{});
}

template<class Key, class Value, avl_compare<Key> Compare>
template<class V>
    requires avl_detail::copy_from_const<Key> &&
             std::constructible_from<Value, V&&>
bool avl_tree<Key, Value, Compare>::add(const Key& key, V&& value) {

    return try_emplace(key, std::forward<V>(value)).second;
}

template<class Key, class Value, avl_compare<Key> Compare>
template<class V>
    requires std::constructible_from<Key, Key&&> &&
             std::constructible_from<Value, V&&>
bool avl_tree<Key, Value, Compare>::add(Key&& key, V&& value) {

    return try_emplace(std::move(key), std::forward<V>(value)).second;
}

template<class Key, class Value, avl_compare<Key> Compare>
template<class... Args>
    requires avl_detail::copy_from_const<Key> &&
             std::constructible_from<Value, Args&&...>
std::pair<Value&, bool> avl_tree<Key, Value, Compare>::try_emplace(
    const Key& key, Args&&... args
) {

    return try_emplace_node(root, key, std::forward<Args>(args)...);
}

template<class Key, class Value, avl_compare<Key> Compare>
template<class... Args>
    requires std::constructible_from<Key, Key&&> &&
             std::constructible_from<Value, Args&&...>
std::pair<Value&, bool> avl_tree<Key, Value, Compare>::try_emplace(
    Key&& key, Args&&... args
) {

    return try_emplace_node(root, std::move(key), std::forward<Args>(args)...);
}

template<class Key, class Value, avl_compare<Key> Compare>
template<class K, class... Args>
std::pair<Value&, bool> avl_tree<Key, Value, Compare>::try_emplace_node(
    std::unique_ptr<node>& current, K&& key, Args&&... args
) {
    if (!current) {
        current = std::make_unique<node>(
            std::forward<K>(key), 
            std::forward<Args>(args)...
        );
        ++size_;

        return {current->value, true};
    }

    const bool go_left = compare_values(key, current->key);
    if (!go_left && !compare_values(current->key, key)) {
        return {current->value, false};
    }

    auto& child = go_left ? current->left : current->right;
    auto result = try_emplace_node(child, std::forward<K>(key), std::forward<Args>(args)...);
    if (result.second) {
        balance(current);
    }

    return result;
}

template<class Key, class Value, avl_compare<Key> Compare>
int avl_tree<Key, Value, Compare>::height(const std::unique_ptr<node>& current) noexcept {
    return current ? current->height : 0;
}

template<class Key, class Value, avl_compare<Key> Compare>
int avl_tree<Key, Value, Compare>::balance_factor(const std::unique_ptr<node>& current) noexcept {
    return height(current->left) - height(current->right);
}

template<class Key, class Value, avl_compare<Key> Compare>
void avl_tree<Key, Value, Compare>::update_height(node& current) noexcept {
    current.height = 1 + std::max(height(current.left), height(current.right));
}

template<class Key, class Value, avl_compare<Key> Compare>
void avl_tree<Key, Value, Compare>::rotate_left(std::unique_ptr<node>& current) noexcept {
    auto next = std::move(current->right);
    current->right = std::move(next->left);
    update_height(*current);
    next->left = std::move(current);
    update_height(*next);
    current = std::move(next);
}

template<class Key, class Value, avl_compare<Key> Compare>
void avl_tree<Key, Value, Compare>::rotate_right(std::unique_ptr<node>& current) noexcept {
    auto next = std::move(current->left);
    current->left = std::move(next->right);
    update_height(*current);
    next->right = std::move(current);
    update_height(*next);
    current = std::move(next);
}

template<class Key, class Value, avl_compare<Key> Compare>
void avl_tree<Key, Value, Compare>::balance(std::unique_ptr<node>& current) noexcept {
    update_height(*current);
    int factor = balance_factor(current);
    if (factor > 1) {
        if (balance_factor(current->left) < 0)
            rotate_left(current->left);
        rotate_right(current);
    }
    else if (factor < -1) {
        if (balance_factor(current->right) > 0)
            rotate_right(current->right);
        rotate_left(current);
    }
}

template<class Key, class Value, avl_compare<Key> Compare>
bool avl_tree<Key, Value, Compare>::remove(const Key& key) {

    const bool removed = erase_node(root, key);
    if (removed) --size_;

    return removed;
}

template<class Key, class Value, avl_compare<Key> Compare>
bool avl_tree<Key, Value, Compare>::erase_node(std::unique_ptr<node>& current, const Key& key) {
    if (!current) return false;

    if (compare_values(key, current->key)) {
        if (!erase_node(current->left, key)) return false;
    }
    else if (compare_values(current->key, key)) {
        if (!erase_node(current->right, key)) return false;
    }
    else {
        auto removed = std::move(current);
        if (!removed->left)
            current = std::move(removed->right);
        else if (!removed->right)
            current = std::move(removed->left);
        else {
            auto next = detach_min(removed->right);
            next->left = std::move(removed->left);
            next->right = std::move(removed->right);
            current = std::move(next);
        }
    }

    if (current) balance(current);
    return true;
}

template<class Key, class Value, avl_compare<Key> Compare>
std::unique_ptr<typename avl_tree<Key, Value, Compare>::node>
avl_tree<Key, Value, Compare>::detach_min(std::unique_ptr<node>& current) noexcept {
    if (!current->left) {
        auto result = std::move(current);
        current = std::move(result->right);
        return result;
    }

    auto result = detach_min(current->left);
    balance(current);
    return result;
}

template<class Key, class Value, avl_compare<Key> Compare>
template<class Visitor>
    requires std::invocable<Visitor&, const Key&, const Value&>
void avl_tree<Key, Value, Compare>::traverse(traversal_order order, Visitor&& visitor) const {

    traverse_node(root.get(), visitor, layout_for(order));
}

template<class Key, class Value, avl_compare<Key> Compare>
template<class Visitor>
    requires std::is_invocable_r_v<bool, Visitor&, const Key&, const Value&>
void avl_tree<Key, Value, Compare>::traverse_from(const Key& lower, Visitor&& visitor) const {

    traverse_from_node(root.get(), lower, visitor);
}

template<class Key, class Value, avl_compare<Key> Compare>
template<class Visitor>
bool avl_tree<Key, Value, Compare>::traverse_from_node(
    const node* current, const Key& lower, Visitor& visitor
) const {
    if (!current) return true;

    if (compare_values(current->key, lower)) {
        return traverse_from_node(current->right.get(), lower, visitor);
    }

    if (!traverse_from_node(current->left.get(), lower, visitor)) return false;

    const bool keep_going = std::invoke(visitor, current->key, current->value);

    return keep_going && traverse_from_node(current->right.get(), lower, visitor);
}

template<class Key, class Value, avl_compare<Key> Compare>
constexpr auto avl_tree<Key, Value, Compare>::layout_for(traversal_order order)
    -> traversal_layout {

    auto index = static_cast<std::size_t>(order);
    if (index >= traversal_layouts.size())
        throw std::invalid_argument("invalid traversal order");

    return traversal_layouts[index];
}

template<class Key, class Value, avl_compare<Key> Compare>
template<class Visitor>
void avl_tree<Key, Value, Compare>::traverse_node(
    const node* current, Visitor& visitor, traversal_layout layout
) {
    if (!current) return;

    const node* first = current->left.get();
    const node* second = current->right.get();
    if (layout.reverse) std::swap(first, second);

    if (layout.root_position == 0) std::invoke(visitor, current->key, current->value);
    traverse_node(first, visitor, layout);
    if (layout.root_position == 1) std::invoke(visitor, current->key, current->value);
    traverse_node(second, visitor, layout);
    if (layout.root_position == 2) std::invoke(visitor, current->key, current->value);
}


template<class Key, class Value, avl_compare<Key> Compare>
template<class Function>
auto avl_tree<Key, Value, Compare>::map(
    Function&& function, traversal_order order
) const -> avl_tree
    requires keys_only && avl_detail::copy_from_const<Compare> &&
             avl_detail::key_mapper<Function, Key> {

    avl_tree result(compare);

    traverse(order, [&](const Key& key, const Value&) {
        result.add(std::invoke(function, key));
    });

    return result;
}

template<class Key, class Value, avl_compare<Key> Compare>
template<class Function>
auto avl_tree<Key, Value, Compare>::map(Function&& function, traversal_order order) const
    requires (!keys_only) && avl_detail::copy_from_const<Key, Compare> &&
             avl_detail::value_mapper<Function, Value> {

    using mapped_value = avl_detail::mapped_value_t<Function, Value>;
    using mapped_tree = avl_tree<Key, mapped_value, Compare>;

    mapped_tree result(compare);
    result.root = map_values_node<mapped_tree>(root.get(), function, layout_for(order));
    result.size_ = size_;

    return result;
}

template<class Key, class Value, avl_compare<Key> Compare>
template<class MappedTree, class Function>
auto avl_tree<Key, Value, Compare>::map_values_node(
    const node* current, Function& function, traversal_layout layout
) -> std::unique_ptr<typename MappedTree::node> {
    if (!current) return nullptr;

    using mapped_node = typename MappedTree::node;
    std::unique_ptr<mapped_node> result;
    auto map_current = [&] {
        result = std::make_unique<mapped_node>(
            current->key, std::invoke(function, current->value)
        );
    };

    const node* first = layout.reverse ? current->right.get() : current->left.get();
    const node* second = layout.reverse ? current->left.get() : current->right.get();
    if (layout.root_position == 0) map_current();
    auto first_child = map_values_node<MappedTree>(first, function, layout);
    if (layout.root_position == 1) map_current();
    auto second_child = map_values_node<MappedTree>(second, function, layout);
    if (layout.root_position == 2) map_current();

    result->height = current->height;
    if (layout.reverse) std::swap(first_child, second_child);
    result->left = std::move(first_child);
    result->right = std::move(second_child);

    return result;
}

template<class Key, class Value, avl_compare<Key> Compare>
template<class Predicate>
auto avl_tree<Key, Value, Compare>::filter(
    Predicate&& predicate, traversal_order order
) const -> avl_tree
    requires copyable_tree && avl_detail::tree_predicate<Predicate, Key, Value> {

    avl_tree result(compare);

    traverse(order, [&](const Key& key, const Value& value) {
        if constexpr (keys_only) {
            if (std::invoke(predicate, key)) result.add(key);
        } else {
            if (std::invoke(predicate, key, value)) result.add(key, value);
        }
    });

    return result;
}

template<class Key, class Value, avl_compare<Key> Compare>
template<class Accumulator, class Function>
Accumulator avl_tree<Key, Value, Compare>::reduce(
    Accumulator initial, Function&& function, traversal_order order
) const requires avl_detail::reducer<Function, Accumulator, element_type> {

    traverse(order, [&](const Key& key, const Value& value) {
        if constexpr (keys_only)
            initial = std::invoke(function, std::move(initial), key);
        else
            initial = std::invoke(function, std::move(initial), value);
    });

    return initial;
}
