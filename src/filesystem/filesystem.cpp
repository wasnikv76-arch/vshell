#include "filesystem.hpp"
#include <sstream>

FileSystem::FileSystem() {
    root = std::make_unique<Node>("root", true);
    current = root.get();
}

Node* FileSystem::findChild(Node* directory, const std::string& name) {
    for (const auto& child : directory->children) {
        if (child->name == name)
            return child.get();
    }
    return nullptr;
}

std::string FileSystem::mkdir(const std::string& name) {
    if (name.empty() || name == "." || name == "..")
        return "mkdir: invalid directory name";

    if (findChild(current, name))
        return "mkdir: name already exists";

    current->children.push_back(
        std::make_unique<Node>(name, true, current)
    );

    return "Directory created: " + name;
}

std::string FileSystem::touch(const std::string& name) {
    if (name.empty() || name == "." || name == "..")
        return "touch: invalid file name";

    if (findChild(current, name))
        return "touch: name already exists";

    current->children.push_back(
        std::make_unique<Node>(name, false, current)
    );

    return "File created: " + name;
}

std::string FileSystem::ls() const {
    std::ostringstream output;

    for (const auto& child : current->children) {
        output << child->name;
        if (child->isDirectory)
            output << "/";
        output << "\n";
    }

    if (current->children.empty())
        return "(empty directory)";

    return output.str();
}

std::string FileSystem::cd(const std::string& name) {
    if (name == "/") {
        current = root.get();
        return "";
    }

    if (name == "..") {
        if (current->parent)
            current = current->parent;
        return "";
    }

    Node* target = findChild(current, name);

    if (!target)
        return "cd: directory not found";

    if (!target->isDirectory)
        return "cd: not a directory";

    current = target;
    return "";
}

std::string FileSystem::pwd() const {
    std::vector<std::string> path;
    Node* temp = current;

    while (temp && temp->parent) {
        path.push_back(temp->name);
        temp = temp->parent;
    }

    std::string result = "/";

    for (auto it = path.rbegin(); it != path.rend(); ++it)
        result += *it + "/";

    if (result.size() > 1)
        result.pop_back();

    return result;
}

std::string FileSystem::rm(const std::string& name) {
    for (auto it = current->children.begin();
         it != current->children.end(); ++it) {

        if ((*it)->name == name) {
            if ((*it)->isDirectory)
                return "rm: cannot remove a directory";

            current->children.erase(it);
            return "File removed: " + name;
        }
    }

    return "rm: file not found";
}

std::string FileSystem::rmdir(const std::string& name) {
    for (auto it = current->children.begin();
         it != current->children.end(); ++it) {

        if ((*it)->name == name) {
            if (!(*it)->isDirectory)
                return "rmdir: not a directory";

            if (!(*it)->children.empty())
                return "rmdir: directory is not empty";

            current->children.erase(it);
            return "Directory removed: " + name;
        }
    }

    return "rmdir: directory not found";
}

std::string FileSystem::writeFile(
    const std::string& name,
    const std::string& content) {

    Node* target = findChild(current, name);

    if (!target)
        return "write: file not found";

    if (target->isDirectory)
        return "write: cannot write to a directory";

    target->content = content;
    return "Text written successfully";
}

std::string FileSystem::cat(const std::string& name) {
    Node* target = findChild(current, name);

    if (!target)
        return "cat: file not found";

    if (target->isDirectory)
        return "cat: is a directory";

    return target->content;
}
