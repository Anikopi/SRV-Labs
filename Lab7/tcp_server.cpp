#include "tcp_message.h"

#include <ws2tcpip.h>

int main() {
    WSADATA data;
    const int startup = WSAStartup(MAKEWORD(2, 2), &data);
    if (startup != 0) {
        std::cerr << "WSAStartup failed, code " << startup << '\n';
        return 1;
    }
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
    int exit_code = 0;
    while (true) {
        const ReceiveResult received = receive_message(client, message, saved);
        if (received != ReceiveResult::message) {
            if (received == ReceiveResult::error) exit_code = 1;
            break;
        }
        std::cout << "Message: " << message << '\n';
        if (message == "#exit") break;
        if (!send_message(client, message)) {
            exit_code = 1;
            break;
        }
    }
    closesocket(client);
    closesocket(listening);
    WSACleanup();
    std::cout << "TCP server stopped\n";
    return exit_code;
}
