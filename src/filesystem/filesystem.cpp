#include <cstdint>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include "filesystem.hpp"
#include <sstream>



FileSystem::FileSystem() {
    root = std::make_unique<Node>("root", true);
}

Node* FileSystem::getRoot() const {
    return root.get();
}

Node* FileSystem::findChild(Node* directory, const std::string& name) {
    for (const auto& child : directory->children) {
        if (child->name == name)
            return child.get();
    }
    return nullptr;
}

std::string FileSystem::mkdir(Node* current, const std::string& name) {
    if (name.empty() || name == "." || name == "..")
        return "mkdir: invalid directory name";

    if (findChild(current, name))
        return "mkdir: name already exists";

    current->children.push_back(
        std::make_unique<Node>(name, true, current)
    );

    return "Directory created: " + name;
}

std::string FileSystem::touch(Node* current, const std::string& name) {
    if (name.empty() || name == "." || name == "..")
        return "touch: invalid file name";

    if (findChild(current, name))
        return "touch: name already exists";

    current->children.push_back(
        std::make_unique<Node>(name, false, current)
    );

    return "File created: " + name;
}

std::string FileSystem::ls(Node* current) const {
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

std::string FileSystem::cd(Node*& current, const std::string& name) {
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

std::string FileSystem::pwd(Node* current) const {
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

std::string FileSystem::rm(Node* current, const std::string& name) {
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

std::string FileSystem::rmdir(Node* current, const std::string& name) {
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
    Node* current,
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

std::string FileSystem::cat(Node* current, const std::string& name) {
    Node* target = findChild(current, name);

    if (!target)
        return "cat: file not found";

    if (target->isDirectory)
        return "cat: is a directory";

    return target->content;
}


namespace {

bool writeAll(int fd, const void* data, size_t size) {
    const char* ptr = static_cast<const char*>(data);

    while (size > 0) {
        ssize_t n = write(fd, ptr, size);
        if (n < 0) {
            if (errno == EINTR) continue;
            return false;
        }
        if (n == 0) return false;

        ptr += n;
        size -= static_cast<size_t>(n);
    }
    return true;
}

bool readAll(int fd, void* data, size_t size) {
    char* ptr = static_cast<char*>(data);

    while (size > 0) {
        ssize_t n = read(fd, ptr, size);
        if (n < 0) {
            if (errno == EINTR) continue;
            return false;
        }
        if (n == 0) return false;

        ptr += n;
        size -= static_cast<size_t>(n);
    }
    return true;
}

bool writeNumber(int fd, uint64_t value) {
    return writeAll(fd, &value, sizeof(value));
}

bool readNumber(int fd, uint64_t& value) {
    return readAll(fd, &value, sizeof(value));
}

bool writeString(int fd, const std::string& value) {
    return writeNumber(fd, value.size()) &&
           writeAll(fd, value.data(), value.size());
}

bool readString(int fd, std::string& value) {
    uint64_t size;

    if (!readNumber(fd, size) || size > 64 * 1024 * 1024)
        return false;

    value.resize(static_cast<size_t>(size));

    return size == 0 || readAll(fd, value.data(), value.size());
}

bool saveNode(int fd, const Node* node) {
    uint8_t type = node->isDirectory ? 1 : 0;

    if (!writeString(fd, node->name) ||
        !writeAll(fd, &type, sizeof(type)) ||
        !writeString(fd, node->content) ||
        !writeNumber(fd, node->children.size()))
        return false;

    for (const auto& child : node->children) {
        if (!saveNode(fd, child.get()))
            return false;
    }

    return true;
}

std::unique_ptr<Node> loadNode(
    int fd, Node* parent, int depth = 0) {

    if (depth > 256)
        return nullptr;

    std::string name;
    std::string content;
    uint8_t type;
    uint64_t childCount;

    if (!readString(fd, name) ||
        !readAll(fd, &type, sizeof(type)) ||
        type > 1 ||
        !readString(fd, content) ||
        !readNumber(fd, childCount) ||
        childCount > 100000)
        return nullptr;

    if (name.empty())
        return nullptr;

    if (type == 0 && childCount != 0)
        return nullptr;

    auto node = std::make_unique<Node>(
        name, type == 1, parent
    );

    node->content = content;

    for (uint64_t i = 0; i < childCount; i++) {
        auto child = loadNode(fd, node.get(), depth + 1);

        if (!child)
            return nullptr;

        node->children.push_back(std::move(child));
    }

    return node;
}

} // anonymous namespace

std::string FileSystem::saveToDisk() {
    int fd = open("vfilesystem.dat", O_WRONLY | O_CREAT | O_TRUNC, 0644);

    if (fd < 0)
        return "Persistence: cannot open save file";

    const char magic[] = "VFS1";

    bool success =
        writeAll(fd, magic, sizeof(magic) - 1) &&
        saveNode(fd, root.get());

    if (close(fd) < 0)
        success = false;

    if (!success)
        return "Persistence: save failed";

    return "Filesystem saved successfully";
}

std::string FileSystem::loadFromDisk() {
    int fd = open("vfilesystem.dat", O_RDONLY);

    if (fd < 0) {
        if (errno == ENOENT)
            return "Persistence: no previous save found";
        return "Persistence: cannot open save file";
    }

    char magic[4];

    if (!readAll(fd, magic, sizeof(magic)) ||
        std::string(magic, sizeof(magic)) != "VFS1") {
        close(fd);
        return "Persistence: invalid save file";
    }

    auto restoredRoot = loadNode(fd, nullptr);

    close(fd);

    if (!restoredRoot ||
        restoredRoot->name != "root" ||
        !restoredRoot->isDirectory) {
        return "Persistence: corrupted save file";
    }

    root = std::move(restoredRoot);

    return "Filesystem restored successfully";
}
