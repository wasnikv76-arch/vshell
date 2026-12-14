#include <iostream>
#include <string>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <cstring>

#include "../Architecture/socket_utils.hpp"

using namespace std;

const char* SOCKET_PATH = "/tmp/vshell.sock";

int main() {
    int clientFd = socket(AF_UNIX, SOCK_STREAM, 0);

    if (clientFd == -1) {
        perror("socket");
        return 1;
    }

    sockaddr_un address{};
    address.sun_family = AF_UNIX;

    strncpy(address.sun_path, SOCKET_PATH,
            sizeof(address.sun_path) - 1);

    if (connect(clientFd, reinterpret_cast<sockaddr*>(&address),
                sizeof(address)) == -1) {
        perror("connect");
        close(clientFd);
        return 1;
    }

    cout << "Connected to vShell server.\n";

    string input;
    string response;

    while (true) {
        cout << "vShell> ";

        if (!getline(cin, input))
            break;

        if (!sendMessage(clientFd, input)) {
            cout << "Failed to send command.\n";
            break;
        }

        if (!receiveMessage(clientFd, response)) {
            cout << "Server disconnected.\n";
            break;
        }

        if (!response.empty())
            cout << response;

        if (input == "exit")
            break;
    }

    close(clientFd);

    return 0;
}
