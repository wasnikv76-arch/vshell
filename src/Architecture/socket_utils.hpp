#ifndef SOCKET_UTILS_HPP
#define SOCKET_UTILS_HPP

#include <string>
#include <cstdint>
#include <sys/socket.h>
#include <arpa/inet.h>

inline bool sendAll(int fd, const void* data, size_t size) {
    const char* ptr = static_cast<const char*>(data);

    while (size > 0) {
        ssize_t sent = send(fd, ptr, size, 0);

        if (sent <= 0)
            return false;

        ptr += sent;
        size -= static_cast<size_t>(sent);
    }

    return true;
}

inline bool receiveAll(int fd, void* data, size_t size) {
    char* ptr = static_cast<char*>(data);

    while (size > 0) {
        ssize_t received = recv(fd, ptr, size, 0);

        if (received <= 0)
            return false;

        ptr += received;
        size -= static_cast<size_t>(received);
    }

    return true;
}

inline bool sendMessage(int fd, const std::string& message) {
    if (message.size() > 1024 * 1024)
        return false;

    uint32_t length = htonl(
        static_cast<uint32_t>(message.size())
    );

    return sendAll(fd, &length, sizeof(length)) &&
           sendAll(fd, message.data(), message.size());
}

inline bool receiveMessage(int fd, std::string& message) {
    uint32_t length;

    if (!receiveAll(fd, &length, sizeof(length)))
        return false;

    length = ntohl(length);

    if (length > 1024 * 1024)
        return false;

    message.resize(length);

    return length == 0 ||
           receiveAll(fd, &message[0], length);
}

#endif
