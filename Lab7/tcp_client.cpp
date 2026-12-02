#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")

static bool send_message(SOCKET socket, const std::string& message) {
    std::string data = message + "\n";
    std::size_t position = 0;
    while (position < data.length()) {
        int result = send(socket, data.c_str() + position, static_cast<int>(data.length() - position), 0);
        if (result <= 0) return false;
        position += result;
    }
    return true;
}

static bool receive_message(SOCKET socket, std::string& message, std::string& saved) {
    for (;;) {
        std::size_t newline = saved.find('\n');
        if (newline != std::string::npos) {
            message = saved.substr(0, newline);
            saved.erase(0, newline + 1);
            return true;
        }
        char part[1024];
        int size = recv(socket, part, sizeof(part), 0);
        if (size <= 0) return false;
        saved.append(part, size);
    }
}

int main() {
    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return 1;
    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(54001);
    inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);
    if (connect(sock, reinterpret_cast<sockaddr*>(&server), sizeof(server)) == SOCKET_ERROR) {
        std::cerr << "connect error\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }
    std::cout << "Connected by TCP. Command: #exit\n";
    std::string message;
    std::string saved;
    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, message)) message = "#exit";
        if (message.empty()) continue;
        if (!send_message(sock, message)) break;
        if (message == "#exit") break;
        std::string echo;
        if (!receive_message(sock, echo, saved)) break;
        std::cout << "Echo: " << echo << '\n';
    }
    closesocket(sock);
    WSACleanup();
    return 0;
}
