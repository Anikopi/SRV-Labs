#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")

int main() {
    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return 1;
    SOCKET listening = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(54001);
    address.sin_addr.s_addr = INADDR_ANY;
    bind(listening, reinterpret_cast<sockaddr*>(&address), sizeof(address));
    listen(listening, SOMAXCONN);
    std::cout << "TCP server started on port 54001\n";
    SOCKET client = accept(listening, nullptr, nullptr);
    if (client == INVALID_SOCKET) return 1;
    std::cout << "Client connected\n";
    char buffer[2048];
    while (true) {
        int bytes = recv(client, buffer, sizeof(buffer), 0);
        if (bytes <= 0) break;
        std::string text(buffer, bytes);
        std::cout << "Message: " << text << '\n';
        send(client, text.c_str(), bytes, 0);
        if (text == "#exit") break;
    }
    closesocket(client);
    closesocket(listening);
    WSACleanup();
    std::cout << "TCP server stopped\n";
    return 0;
}
