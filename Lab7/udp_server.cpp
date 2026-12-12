#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>

int main() {
    WSADATA data;
    const int startup = WSAStartup(MAKEWORD(2, 2), &data);
    if (startup != 0) {
        std::cerr << "WSAStartup failed, code " << startup << '\n';
        return 1;
    }
    SOCKET server = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (server == INVALID_SOCKET) {
        std::cerr << "socket failed, code " << WSAGetLastError() << '\n';
        WSACleanup();
        return 1;
    }
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(54000);
    address.sin_addr.s_addr = INADDR_ANY;
    if (bind(server, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == SOCKET_ERROR) {
        std::cerr << "bind failed, code " << WSAGetLastError() << '\n';
        closesocket(server);
        WSACleanup();
        return 1;
    }
    std::cout << "UDP server started on port 54000\n";
    char buffer[2048];
    sockaddr_in client{};
    while (true) {
        int client_size = sizeof(client);
        int bytes = recvfrom(server, buffer, sizeof(buffer), 0,
                             reinterpret_cast<sockaddr*>(&client), &client_size);
        if (bytes == SOCKET_ERROR) {
            int error = WSAGetLastError();
            std::cerr << "recvfrom failed, code " << error << '\n';
            if (error == WSAEMSGSIZE) continue;
            closesocket(server);
            WSACleanup();
            return 1;
        }
        if (bytes == 0) {
            std::cout << "Received: [empty]\n";
            continue;
        }
        std::string text(buffer, bytes);
        std::cout << "Received: " << text << '\n';
        if (text == "#exit") break;
    }
    closesocket(server);
    WSACleanup();
    std::cout << "UDP server stopped\n";
    return 0;
}
