#pragma once

#include <algorithm>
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

template<class Compare, class T>
concept avl_compare = std::strict_weak_order<const Compare&, const T&, const T&>;

template<class Key, class Value = std::monostate, avl_compare<Key> Compare = std::less<Key>>
class avl_tree {
    private:
        struct node {
            const Key key;
            Value value;
            int height = 1;
            std::unique_ptr<node> left;
            std::unique_ptr<node> right;

            template<class K, class V>
            node(K&& key, V&& value);
        };

        Compare compare{};
        std::unique_ptr<node> root;
        std::size_t size_ = 0;
        
    public:
        avl_tree() requires std::default_initializable<Compare> = default;
        
        explicit avl_tree(const Compare& compare)
            requires std::constructible_from<Compare, const Compare&>;

        explicit avl_tree(Compare&& compare)
            requires std::constructible_from<Compare, Compare&&>;
            
        avl_tree(const avl_tree& other)
            requires std::constructible_from<Key, const Key&> &&
                     std::constructible_from<Value, const Value&> &&
                     std::constructible_from<Compare, const Compare&>;
                     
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
        bool contains(const Key& value) const;

        bool insert(const Key& key)
            requires std::same_as<Value, std::monostate> &&
                     std::constructible_from<Key, const Key&>;
        bool insert(Key&& key)
            requires std::same_as<Value, std::monostate> &&
                     std::constructible_from<Key, Key&&>;

        template<class V>
            requires std::constructible_from<Key, const Key&> &&
                     std::constructible_from<Value, V&&>
        bool insert(const Key& key, V&& value);

        template<class V>
            requires std::constructible_from<Key, Key&&> &&
                     std::constructible_from<Value, V&&>
        bool insert(Key&& key, V&& value);

        bool erase(const Key& key);

        template<class Visitor>
            requires std::invocable<Visitor&, const Key&, const Value&>
        void traverse(traversal_order order, Visitor&& visitor) const;

    private:
        bool compare_values(const Key& left, const Key& right) const;

        node* find_node(const Key& key) const;

        template<class K, class V>
        bool insert_node(std::unique_ptr<node>& current, K&& key, V&& value);
        bool erase_node(std::unique_ptr<node>& current, const Key& value);
        
        static int height(const std::unique_ptr<node>& current) noexcept;
        static int balance_factor(const std::unique_ptr<node>& current) noexcept;
        static void update_height(node& current) noexcept;

        static void rotate_left(std::unique_ptr<node>& current) noexcept;
        static void rotate_right(std::unique_ptr<node>& current) noexcept;
        static void balance(std::unique_ptr<node>& current) noexcept;

        static std::unique_ptr<node> detach_min(std::unique_ptr<node>& current) noexcept;

        static std::unique_ptr<node> clone(const node* current);

        template<class Visitor>
        static void traverse_node(
            const node* current, Visitor& visitor, int root_position, bool reverse
        );

        template<class K, class V, avl_compare<K> C, class Formatter>
            requires std::invocable<Formatter&, std::ostream&, const K&, const V&>
        friend void print_tree(
            const avl_tree<K, V, C>& tree, std::ostream& stream, Formatter&& formatter
        );

        friend struct avl_tree_test_access;
};

template<class Key, class Compare = std::less<Key>>
using avl_set = avl_tree<Key, std::monostate, Compare>;

template<class Key, class Value, class Compare = std::less<Key>>
using avl_map = avl_tree<Key, Value, Compare>;

template<class Key, class Value, avl_compare<Key> Compare>
template<class K, class V>
avl_tree<Key, Value, Compare>::node::node(K&& key, V&& value)
    : key(std::forward<K>(key)), value(std::forward<V>(value)) {}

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
    requires std::constructible_from<Key, const Key&> &&
             std::constructible_from<Value, const Value&> &&
             std::constructible_from<Compare, const Compare&>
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
bool avl_tree<Key, Value, Compare>::contains(const Key& key) const {
    return find_node(key) != nullptr;
}

template<class Key, class Value, avl_compare<Key> Compare>
bool avl_tree<Key, Value, Compare>::insert(const Key& key)
    requires std::same_as<Value, std::monostate> &&
             std::constructible_from<Key, const Key&> {
    return insert(key, std::monostate{});
}

template<class Key, class Value, avl_compare<Key> Compare>
bool avl_tree<Key, Value, Compare>::insert(Key&& key)
    requires std::same_as<Value, std::monostate> &&
             std::constructible_from<Key, Key&&> {
    return insert(std::move(key), std::monostate{});
}

template<class Key, class Value, avl_compare<Key> Compare>
template<class V>
    requires std::constructible_from<Key, const Key&> &&
             std::constructible_from<Value, V&&>
bool avl_tree<Key, Value, Compare>::insert(const Key& key, V&& value) {
    return insert_node(root, key, std::forward<V>(value));
}

template<class Key, class Value, avl_compare<Key> Compare>
template<class V>
    requires std::constructible_from<Key, Key&&> &&
             std::constructible_from<Value, V&&>
bool avl_tree<Key, Value, Compare>::insert(Key&& key, V&& value) {
    return insert_node(root, std::move(key), std::forward<V>(value));
}

template<class Key, class Value, avl_compare<Key> Compare>
template<class K, class V>
bool avl_tree<Key, Value, Compare>::insert_node(
    std::unique_ptr<node>& current, K&& key, V&& value
) {
    if (!current) {
        current = std::make_unique<node>(std::forward<K>(key), std::forward<V>(value));
        ++size_;
        return true;
    }

    bool inserted;
    if (compare_values(key, current->key))
        inserted = insert_node(current->left, std::forward<K>(key), std::forward<V>(value));
    else if (compare_values(current->key, key))
        inserted = insert_node(current->right, std::forward<K>(key), std::forward<V>(value));
    else
        return false;

    if (inserted) balance(current);
    return inserted;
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
bool avl_tree<Key, Value, Compare>::erase(const Key& key) {
    bool erased = erase_node(root, key);
    if (erased) --size_;
    return erased;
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
    switch (order) {
        case traversal_order::root_left_right:
            traverse_node(root.get(), visitor, 0, false);
            break;
        case traversal_order::root_right_left:
            traverse_node(root.get(), visitor, 0, true);
            break;
        case traversal_order::left_root_right:
            traverse_node(root.get(), visitor, 1, false);
            break;
        case traversal_order::right_root_left:
            traverse_node(root.get(), visitor, 1, true);
            break;
        case traversal_order::left_right_root:
            traverse_node(root.get(), visitor, 2, false);
            break;
        case traversal_order::right_left_root:
            traverse_node(root.get(), visitor, 2, true);
            break;
        default:
            throw std::invalid_argument("invalid traversal order");
    }
}

template<class Key, class Value, avl_compare<Key> Compare>
template<class Visitor>
void avl_tree<Key, Value, Compare>::traverse_node(
    const node* current, Visitor& visitor, int root_position, bool reverse
) {
    if (!current) return;

    const node* first = current->left.get();
    const node* second = current->right.get();
    if (reverse) std::swap(first, second);

    if (root_position == 0) std::invoke(visitor, current->key, current->value);
    traverse_node(first, visitor, root_position, reverse);
    if (root_position == 1) std::invoke(visitor, current->key, current->value);
    traverse_node(second, visitor, root_position, reverse);
    if (root_position == 2) std::invoke(visitor, current->key, current->value);
}
