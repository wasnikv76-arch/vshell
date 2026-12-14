
#ifndef FILESYSTEM_HPP
#define FILESYSTEM_HPP

#include <string>
#include <vector>
#include <memory>

struct Node {
    std::string name;
    bool isDirectory;

    Node* parent;

    std::vector<std::unique_ptr<Node>> children;

    Node(std::string nodeName, bool directory, Node* parentNode = nullptr)
        : name(nodeName),
          isDirectory(directory),
          parent(parentNode) {}
};

#endif







