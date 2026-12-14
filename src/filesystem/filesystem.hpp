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
    Node* current;

    Node* findChild(Node* directory, const std::string& name);

public:
    FileSystem();

    std::string mkdir(const std::string& name);
    std::string touch(const std::string& name);
    std::string ls() const;
    std::string cd(const std::string& name);
    std::string pwd() const;
    std::string rm(const std::string& name);
    std::string rmdir(const std::string& name);
    std::string writeFile(const std::string& name, const std::string& content);
    std::string cat(const std::string& name);
    
    std::string saveToDisk();
    std::string loadFromDisk();
};

#endif
