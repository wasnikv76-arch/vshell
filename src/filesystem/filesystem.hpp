#ifndef FILESYSTEM_HPP
#define FILESYSTEM_HPP

#include <string>
#include <vector>
#include <memory>

struct Node {
    std::string name;
    bool isDirectory;
    std::string content;

    Node* parent;
    std::vector<std::unique_ptr<Node>> children;

    Node(std::string nodeName, bool directory, Node* parentNode = nullptr)
        : name(nodeName),
          isDirectory(directory),
          content(""),
          parent(parentNode) {}
};

class FileSystem {
private:
    std::unique_ptr<Node> root;

    Node* findChild(Node* directory, const std::string& name);

public:
    FileSystem();

    Node* getRoot() const;

    std::string mkdir(Node* current, const std::string& name);
    std::string touch(Node* current, const std::string& name);
    std::string ls(Node* current) const;
    std::string cd(Node*& current, const std::string& name);
    std::string pwd(Node* current) const;
    std::string rm(Node* current, const std::string& name);
    std::string rmdir(Node* current, const std::string& name);
    std::string writeFile(Node* current, const std::string& name,
                          const std::string& content);
    std::string cat(Node* current, const std::string& name);

    std::string saveToDisk();
    std::string loadFromDisk();
};

#endif
