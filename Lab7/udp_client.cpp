#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")

int main() {
    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return 1;
    SOCKET sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(54000);
    inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);
    std::string message;
    const std::size_t max_message = 2048;
    std::cout << "UDP messaging, command #exit finishes work\n";
    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, message)) message = "#exit";
        if (message.size() > max_message) {
            std::cerr << "Message is too long, maximum is 2048 bytes\n";
            continue;
        }
        int result = sendto(sock, message.c_str(), static_cast<int>(message.size()), 0,
                            reinterpret_cast<sockaddr*>(&server), sizeof(server));
        if (result == SOCKET_ERROR) {
            int error = WSAGetLastError();
            std::cerr << "sendto error: " << error << '\n';
            closesocket(sock);
            WSACleanup();
            return 1;
        }
        if (message == "#exit") break;
    }
    closesocket(sock);
    WSACleanup();
    return 0;
}
