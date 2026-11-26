#pragma once

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

template<class Tree>
struct tree_list {
    private:
        std::vector<Tree> trees{1};
        std::size_t next_id = 2;

    public:
        std::vector<std::string> labels{"Дерево 1"};
        int selected = 0;

        Tree& current();
        const Tree& current() const;
        void append(Tree tree, std::string_view label);
        void erase_selected();
};

template<class Tree>
Tree& tree_list<Tree>::current() {

    return trees[selected];
}

template<class Tree>
const Tree& tree_list<Tree>::current() const {

    return trees[selected];
}

template<class Tree>
void tree_list<Tree>::append(Tree tree, std::string_view label) {

    auto title = std::string(label) + " " + std::to_string(next_id);
    labels.push_back(std::move(title));
    try {
        trees.push_back(std::move(tree));
    } catch (...) {
        labels.pop_back();
        throw;
    }

    selected = static_cast<int>(trees.size()) - 1;
    ++next_id;
}

template<class Tree>
void tree_list<Tree>::erase_selected() {

    if (trees.size() == 1) {
        auto title = "Дерево " + std::to_string(next_id);
        current() = Tree{};
        labels.front() = std::move(title);
        ++next_id;
        return;
    }

    trees.erase(trees.begin() + selected);
    labels.erase(labels.begin() + selected);
    selected = std::min(selected, static_cast<int>(trees.size()) - 1);
}
