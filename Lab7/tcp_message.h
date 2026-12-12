#pragma once

#include <algorithm>
#include <climits>
#include <iostream>
#include <string>
#include <winsock2.h>

enum class ReceiveResult { message, closed, error };
inline constexpr std::size_t max_message_size = 2048;

inline bool send_message(SOCKET socket, const std::string& message) {
    if (message.size() > max_message_size || message.find('\n') != std::string::npos) {
        std::cerr << "Message must be one line of at most 2048 bytes\n";
        return false;
    }
    const std::string data = message + '\n';
    std::size_t position = 0;
    while (position < data.size()) {
        const auto remaining = data.size() - position;
        const int length = static_cast<int>((std::min)(remaining, std::size_t{INT_MAX}));
        const int sent = send(socket, data.data() + position, length, 0);
        if (sent == SOCKET_ERROR) {
            const int error = WSAGetLastError();
            std::cerr << "send failed, code " << error << '\n';
            return false;
        }
        if (sent == 0) {
            std::cerr << "send made no progress\n";
            return false;
        }
        position += static_cast<std::size_t>(sent);
    }
    return true;
}

inline ReceiveResult receive_message(SOCKET socket, std::string& message, std::string& saved) {
    for (;;) {
        const std::size_t newline = saved.find('\n');
        if (newline != std::string::npos) {
            if (newline > max_message_size) {
                std::cerr << "Received message is too long\n";
                return ReceiveResult::error;
            }
            message = saved.substr(0, newline);
            saved.erase(0, newline + 1);
            return ReceiveResult::message;
        }
        if (saved.size() > max_message_size) {
            std::cerr << "Received message is too long\n";
            return ReceiveResult::error;
        }

        char part[1024];
        const int size = recv(socket, part, sizeof(part), 0);
        if (size == SOCKET_ERROR) {
            const int error = WSAGetLastError();
            std::cerr << "recv failed, code " << error << '\n';
            return ReceiveResult::error;
        }
        if (size == 0) {
            if (saved.empty()) return ReceiveResult::closed;
            std::cerr << "Connection closed in the middle of a message\n";
            return ReceiveResult::error;
        }
        saved.append(part, static_cast<std::size_t>(size));
    }
}
