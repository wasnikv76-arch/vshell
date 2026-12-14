#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <functional>
#include "../src/filesystem/filesystem.hpp"

using namespace std;

vector<string> tokenize(const string& input) {
    vector<string> tokens;
    string current;
    bool insideQuotes = false;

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
        cout << "vShell: missing closing quote\n";
        return {};
    }

    if (!current.empty())
        tokens.push_back(current);

    return tokens;
}

int main() {
    FileSystem fs;

    cout << fs.loadFromDisk() << "\n";

    using Command = function<void(const vector<string>&)>;

    unordered_map<string, Command> commands = {

        {"pwd", [&](const vector<string>& args) {
            cout << fs.pwd() << "\n";
        }},

        {"ls", [&](const vector<string>& args) {
            cout << fs.ls();
        }},

        {"mkdir", [&](const vector<string>& args) {
            if (args.empty()) {
                cout << "mkdir: missing directory name\n";
                return;
            }
            cout << fs.mkdir(args[0]) << "\n";
        }},

        {"touch", [&](const vector<string>& args) {
            if (args.empty()) {
                cout << "touch: missing file name\n";
                return;
            }
            cout << fs.touch(args[0]) << "\n";
        }},

        {"cd", [&](const vector<string>& args) {
            if (args.empty()) {
                cout << "cd: missing directory name\n";
                return;
            }

            string result = fs.cd(args[0]);
            if (!result.empty())
                cout << result << "\n";
        }},

        {"rm", [&](const vector<string>& args) {
            if (args.empty()) {
                cout << "rm: missing file name\n";
                return;
            }
            cout << fs.rm(args[0]) << "\n";
        }},

        {"rmdir", [&](const vector<string>& args) {
            if (args.empty()) {
                cout << "rmdir: missing directory name\n";
                return;
            }
            cout << fs.rmdir(args[0]) << "\n";
        }},

        {"cat", [&](const vector<string>& args) {
            if (args.empty()) {
                cout << "cat: missing file name\n";
                return;
            }
            cout << fs.cat(args[0]) << "\n";
        }},

        {"echo", [&](const vector<string>& args) {
            size_t position = args.size();

            for (size_t i = 0; i < args.size(); i++) {
                if (args[i] == ">" || args[i] == ">>") {
                    position = i;
                    break;
                }
            }

            string content;
            for (size_t i = 0; i < position; i++) {
                if (i > 0) content += " ";
                content += args[i];
            }

            if (position == args.size()) {
                cout << content << "\n";
                return;
            }

            if (position + 1 >= args.size()) {
                cout << "echo: missing file name\n";
                return;
            }

            cout << fs.writeFile(args[position + 1], content) << "\n";
        }},

        {"help", [&](const vector<string>& args) {
            cout << "Commands: pwd, ls, mkdir, cd, touch, rm, rmdir, cat, echo, help, exit\n";
        }}
    };

    string input;

    while (true) {
        cout << "vShell> ";

        if (!getline(cin, input))
            break;

        vector<string> tokens = tokenize(input);

        if (tokens.empty())
            continue;

        string command = tokens[0];
        vector<string> args(tokens.begin() + 1, tokens.end());

        if (command == "exit") {
        cout << fs.saveToDisk() << "\n";
        cout << "Exiting vShell...\n";
        break;
        }

        auto it = commands.find(command);

        if (it == commands.end()) {
            cout << "Unknown command: " << command << "\n";
            continue;
        }

        it->second(args);
    }

    return 0;
}

