
#include <iostream>
#include <string>
#include <vector>
#include <cstring>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include <thread>
#include <mutex>

#include "../filesystem/filesystem.hpp"
#include "../Architecture/socket_utils.hpp"

using namespace std;

const char* SOCKET_PATH = "/tmp/vshell.sock";

// Split a command into tokens, respecting double quotes.
vector<string> tokenize(const string& input, bool& valid) {
    vector<string> tokens;
    string current;
    bool insideQuotes = false;

    valid = true;

    for (char ch : input) {
        if (ch == '"') {
            insideQuotes = !insideQuotes;
        }
        else if (ch == ' ' && !insideQuotes) {
            if (!current.empty()) {
                tokens.push_back(current);
                current.clear();
            }
        }
        else {
            current += ch;
        }
    }

    if (insideQuotes) {
        valid = false;
        return {};
    }

    if (!current.empty())
        tokens.push_back(current);

    return tokens;
}

// Execute a command on the server-owned filesystem.
string executeCommand(FileSystem& fs, Node*& current,
                      mutex& fsMutex, const string& request) {
    lock_guard<mutex> lock(fsMutex);
    bool valid;
    vector<string> tokens = tokenize(request, valid);

    if (!valid)
        return "vShell: missing closing quote\n";

    if (tokens.empty())
        return "";

    string command = tokens[0];
    vector<string> args(tokens.begin() + 1, tokens.end());

    if (command == "pwd") {
        return fs.pwd(current) + "\n";
    }

    if (command == "ls") {
        return fs.ls(current);
    }

    if (command == "mkdir") {
        if (args.empty())
            return "mkdir: missing directory name\n";

        return fs.mkdir(current, args[0]) + "\n";
    }

    if (command == "touch") {
        if (args.empty())
            return "touch: missing file name\n";

        return fs.touch(current, args[0]) + "\n";
    }

    if (command == "cd") {
        if (args.empty())
            return "cd: missing directory name\n";

        return fs.cd(current, args[0]);
    }

    if (command == "rm") {
        if (args.empty())
            return "rm: missing file name\n";

        return fs.rm(current, args[0]) + "\n";
    }

    if (command == "rmdir") {
        if (args.empty())
            return "rmdir: missing directory name\n";

        return fs.rmdir(current, args[0]) + "\n";
    }

    if (command == "cat") {
        if (args.empty())
            return "cat: missing file name\n";

        return fs.cat(current, args[0]) + "\n";
    }

    if (command == "echo") {
        size_t position = args.size();

        for (size_t i = 0; i < args.size(); i++) {
            if (args[i] == ">" || args[i] == ">>") {
                position = i;
                break;
            }
        }

        string content;

        for (size_t i = 0; i < position; i++) {
            if (i > 0)
                content += " ";

            content += args[i];
        }

        if (position == args.size())
            return content + "\n";

        if (position + 1 >= args.size())
            return "echo: missing file name\n";

        return fs.writeFile(current, args[position + 1], content);
    }

    if (command == "help") {
        return "Commands: pwd, ls, mkdir, cd, touch, rm, rmdir, cat, echo, help, exit\n";
    }

    return "Unknown command: " + command + "\n";
}


void handleClient(int clientFd, FileSystem& fs, mutex& fsMutex) {
	Node* current = fs.getRoot();
    string request;

    while (receiveMessage(clientFd, request)) {
        if (request == "exit") {
            string result;

            {
                lock_guard<mutex> lock(fsMutex);
                result = fs.saveToDisk();
            }

            sendMessage(clientFd, result + "\nClient disconnected.\n");
            break;
        }

        string response = executeCommand(fs, current, fsMutex, request);

        if (!sendMessage(clientFd, response))
            break;
    }

    close(clientFd);
    cout << "Client disconnected.\n";
}


int main() {
    // The server owns the filesystem.
    FileSystem fs;
    
    mutex fsMutex;

    cout << fs.loadFromDisk() << "\n";

    int serverFd = socket(AF_UNIX, SOCK_STREAM, 0);

    if (serverFd == -1) {
        perror("socket");
        return 1;
    }

    sockaddr_un address{};
    address.sun_family = AF_UNIX;

    strncpy(address.sun_path, SOCKET_PATH,
            sizeof(address.sun_path) - 1);

    unlink(SOCKET_PATH);

    if (bind(serverFd, reinterpret_cast<sockaddr*>(&address),
             sizeof(address)) == -1) {
        perror("bind");
        close(serverFd);
        return 1;
    }

    if (listen(serverFd, 5) == -1) {
        perror("listen");
        close(serverFd);
        unlink(SOCKET_PATH);
        return 1;
    }

    cout << "vShell server is listening...\n";

        // Accept multiple clients concurrently.
    vector<thread> clientThreads;

    while (true) {
        int clientFd = accept(serverFd, nullptr, nullptr);

        if (clientFd == -1) {
            perror("accept");
            break;
        }

        cout << "Client connected.\n";

        clientThreads.emplace_back([clientFd, &fs, &fsMutex]() {
            handleClient(clientFd, fs, fsMutex);
        });
    }

    // Wait for all client threads before destroying shared resources.
    for (thread& clientThread : clientThreads) {
        if (clientThread.joinable())
            clientThread.join();
    }

    close(serverFd);
    unlink(SOCKET_PATH);

    cout << "Server stopped.\n";

    return 0;
}
