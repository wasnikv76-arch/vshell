#include "../src/filesystem/filesystem.hpp"
#include <iostream>

int main() {
    Node root("root", true);

    auto child = std::make_unique<Node>("documents", true, &root);
    root.children.push_back(std::move(child));

    std::cout << "Root: " << root.name << '\n';
    std::cout << "Child: " << root.children[0]->name << '\n';
    std::cout << "Child's parent: " << root.children[0]->parent->name << '\n';
}
