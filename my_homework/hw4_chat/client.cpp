// Клиент чата: имя пользователя + асинхронный приём сообщений в отдельном потоке.
#include <atomic>
#include <iostream>
#include <string>
#include <thread>

#include "platform.hpp"

std::atomic<bool> running{true};

// Поток приема: печатает все, что пришло от сервера
void receiveLoop(socket_t sock)
{
    char buffer[1024];
    while (running)
    {
        long long bytes = recvSome(sock, buffer, sizeof(buffer));
        if (bytes <= 0)
        {
            if (running)
                std::cout << "Server closed connection." << std::endl;
            running = false;
            break;
        }
        std::cout.write(buffer, bytes);
        std::cout << std::flush;
    }
}

int main()
{
    NetInit netInit;

    socket_t sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET)
    {
        std::cerr << "Could not create socket: " << lastError() << std::endl;
        return 1;
    }

    std::cout << "Enter your name:" << std::endl;
    std::string name;
    std::getline(std::cin, name);

    std::cout << "Enter server address [xxx.xxx.xxx.xxx:ppppp]:" << std::endl;
    std::string ipFull;
    std::getline(std::cin, ipFull);

    const std::size_t colon = ipFull.find(':');
    if (colon == std::string::npos)
    {
        std::cerr << "Wrong address format!" << std::endl;
        closeSocket(sock);
        return 1;
    }
    const uint16_t port = static_cast<uint16_t>(std::stoi(ipFull.substr(colon + 1)));
    const std::string ip = ipFull.substr(0, colon);

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    inet_pton(AF_INET, ip.c_str(), &address.sin_addr);

    if (connect(sock, reinterpret_cast<sockaddr*>(&address), sizeof(sockaddr_in)) != 0)
    {
        std::cerr << "Could not connect to " << ipFull << ": " << lastError() << std::endl;
        closeSocket(sock);
        return 1;
    }

    sendAll(sock, name + "\n");   // первое сообщение - имя

    std::cout << "Connected! Type messages (Ctrl+D / Ctrl+Z to exit):" << std::endl;

    std::thread receiver(receiveLoop, sock);

    std::string line;
    while (running && std::getline(std::cin, line))
    {
        if (line.empty())
            continue;
        if (!sendAll(sock, line + "\n"))
        {
            std::cerr << "Could not send data!" << std::endl;
            break;
        }
    }

    running = false;
    shutdownSocket(sock);   // будим поток приема
    receiver.join();
    closeSocket(sock);
    return 0;
}
