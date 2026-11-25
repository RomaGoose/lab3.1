#pragma once

#include "avl_tree.hpp"

#include <ostream>
#include <string>

template<class T, avl_compare<T> Compare, class Formatter>
    requires std::invocable<Formatter&, std::ostream&, const T&>
void print_tree(const avl_tree<T, Compare>& tree, std::ostream& stream, Formatter&& formatter) {
    if (!tree.root) {
        stream << "(пусто)\n";
        return;
    }

    using node = typename avl_tree<T, Compare>::node;
    auto print_children = [&](auto&& self, const node* current, const std::string& prefix) -> void {
        const std::pair<const node*, const char*> children[] = {
            {current->left.get(), "L"}, {current->right.get(), "R"}
        };

        for (auto [child, side] : children) {
            if (!child) continue;

            bool last = !current->right || child == current->right.get();
            stream << prefix << (last ? "└── " : "├── ") << side << ": ";
            std::invoke(formatter, stream, child->value);
            stream << '\n';
            self(self, child, prefix + (last ? "    " : "│   "));
        }
    };

    std::invoke(formatter, stream, std::as_const(tree.root->value));
    stream << '\n';
    print_children(print_children, tree.root.get(), "");
}
