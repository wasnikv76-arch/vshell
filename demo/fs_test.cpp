#include "../src/filesystem/filesystem.hpp"
#include <iostream>

int main() {
    FileSystem fs;

    std::cout << "Initial path: " << fs.pwd() << "\n";

    std::cout << fs.mkdir("documents") << "\n";
    std::cout << fs.mkdir("projects") << "\n";

    std::cout << "\nContents:\n" << fs.ls();

    fs.cd("documents");
    fs.touch("notes.txt");
    fs.writeFile("notes.txt", "Hello from vShell!");

    std::cout << "\nFile content: " << fs.cat("notes.txt") << "\n";
    std::cout << "Current path: " << fs.pwd() << "\n";

    std::cout << fs.rm("notes.txt") << "\n";

    fs.cd("..");
    std::cout << "Back to: " << fs.pwd() << "\n";

    
    std::cout << fs.rmdir("documents") << "\n";
    std::cout << fs.pwd() << "\n";
    std::cout << fs.ls();
    std::cout<< "Current path: " << fs.pwd() << "\n";
}
