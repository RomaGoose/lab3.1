#pragma once

#include <concepts>
#include <functional>
#include <type_traits>
#include <utility>
#include <variant>

template<class Compare, class T>
concept avl_compare = std::strict_weak_order<const Compare&, const T&, const T&>;

namespace avl_detail {

template<class Value>
concept keys_only = std::same_as<Value, std::monostate>;

template<class... Types>
concept copy_from_const = (std::constructible_from<Types, const Types&> && ...);

template<class Function, class Element>
using map_result_t = std::invoke_result_t<Function&, const Element&>;

template<class Function, class Key>
concept key_mapper = std::invocable<Function&, const Key&> &&
    std::same_as<map_result_t<Function, Key>, Key> &&
    std::constructible_from<Key, Key&&>;

template<class Function, class Value>
using mapped_value_t = std::remove_cvref_t<map_result_t<Function, Value>>;

template<class Function, class Value>
concept value_mapper = std::invocable<Function&, const Value&> &&
    std::is_object_v<mapped_value_t<Function, Value>> &&
    std::constructible_from<mapped_value_t<Function, Value>, map_result_t<Function, Value>>;

template<class Predicate, class Key, class Value>
concept tree_predicate =
    (keys_only<Value> && std::predicate<Predicate&, const Key&>) ||
    (!keys_only<Value> && std::predicate<Predicate&, const Key&, const Value&>);

template<class Function, class Accumulator, class Element>
concept reducer = std::move_constructible<Accumulator> &&
    requires (Accumulator& acc, Function& fn, const Element& element) {
        acc = std::invoke(fn, std::move(acc), element);
    };

}
