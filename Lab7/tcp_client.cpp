#include "tcp_message.h"

#include <ws2tcpip.h>

int main() {
    WSADATA data;
    const int startup = WSAStartup(MAKEWORD(2, 2), &data);
    if (startup != 0) {
        std::cerr << "WSAStartup failed, code " << startup << '\n';
        return 1;
    }
    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET) {
        std::cerr << "socket failed, code " << WSAGetLastError() << '\n';
        WSACleanup();
        return 1;
    }
    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(54001);
    if (inet_pton(AF_INET, "127.0.0.1", &server.sin_addr) != 1) {
        std::cerr << "Invalid server address\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }
    if (connect(sock, reinterpret_cast<sockaddr*>(&server), sizeof(server)) == SOCKET_ERROR) {
        std::cerr << "connect failed, code " << WSAGetLastError() << '\n';
        closesocket(sock);
        WSACleanup();
        return 1;
    }
    std::cout << "Connected by TCP. Command: #exit\n";
    std::string message;
    std::string saved;
    int exit_code = 0;
    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, message)) message = "#exit";
        if (message.empty()) continue;
        if (message.size() > max_message_size) {
            std::cerr << "Message is too long, maximum is 2048 bytes\n";
            continue;
        }
        if (!send_message(sock, message)) {
            exit_code = 1;
            break;
        }
        if (message == "#exit") break;
        std::string echo;
        const ReceiveResult received = receive_message(sock, echo, saved);
        if (received != ReceiveResult::message) {
            if (received == ReceiveResult::closed) {
                std::cerr << "Connection closed before the echo\n";
            }
            exit_code = 1;
            break;
        }
        std::cout << "Echo: " << echo << '\n';
    }
    closesocket(sock);
    WSACleanup();
    return exit_code;
}
