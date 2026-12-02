#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")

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
        return 1;
    }
    std::cout << "Connected by TCP. Command: #exit\n";
    std::string message;
    char buffer[1024];
    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, message)) message = "#exit";
        send(sock, message.c_str(), static_cast<int>(message.size()), 0);
        int bytes = recv(sock, buffer, sizeof(buffer), 0);
        if (bytes > 0 && message != "#exit") std::cout << "Echo: " << std::string(buffer, bytes) << '\n';
        if (message == "#exit") break;
    }
    closesocket(sock);
    WSACleanup();
    return 0;
}
