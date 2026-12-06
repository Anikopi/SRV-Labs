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
    SOCKET listening = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listening == INVALID_SOCKET) {
        std::cerr << "socket failed, code " << WSAGetLastError() << '\n';
        WSACleanup();
        return 1;
    }
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(54001);
    address.sin_addr.s_addr = INADDR_ANY;
    if (bind(listening, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == SOCKET_ERROR) {
        std::cerr << "bind failed, code " << WSAGetLastError() << '\n';
        closesocket(listening);
        WSACleanup();
        return 1;
    }
    if (listen(listening, SOMAXCONN) == SOCKET_ERROR) {
        std::cerr << "listen failed, code " << WSAGetLastError() << '\n';
        closesocket(listening);
        WSACleanup();
        return 1;
    }
    std::cout << "TCP server started on port 54001\n";
    SOCKET client = accept(listening, nullptr, nullptr);
    if (client == INVALID_SOCKET) {
        std::cerr << "accept failed, code " << WSAGetLastError() << '\n';
        closesocket(listening);
        WSACleanup();
        return 1;
    }
    std::cout << "Client connected\n";
    std::string saved;
    std::string message;
    while (receive_message(client, message, saved)) {
        std::cout << "Message: " << message << '\n';
        if (message == "#exit") break;
        if (!send_message(client, message)) break;
    }
    closesocket(client);
    closesocket(listening);
    WSACleanup();
    std::cout << "TCP server stopped\n";
    return 0;
}
