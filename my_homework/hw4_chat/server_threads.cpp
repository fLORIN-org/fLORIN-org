// ДЗ №4, части 1-2: чат-сервер, на каждого клиента свой поток.
// Протокол: клиент сначала шлет имя, затем сообщения; каждое заканчивается '\n'.
#include <algorithm>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "platform.hpp"

std::vector<socket_t> clients;   // дескрипторы ВСЕХ клиентов, известны каждому потоку
std::mutex clientsMutex;         // синхронизация доступа к списку

// Отправить сообщение всем, кроме отправителя
void broadcast(socket_t sender, const std::string& msg)
{
    std::string out = msg + "\n";
    std::lock_guard<std::mutex> lock(clientsMutex);
    for (socket_t c : clients)
    {
        if (c != sender)
            sendAll(c, out);
    }
}

void handleClient(socket_t client)
{
    std::string name;      // имя пользователя (первая строка)
    std::string pending;   // накопленные данные до символа '\n'
    char buffer[1024];

    while (true)
    {
        long long bytes = recvSome(client, buffer, sizeof(buffer));
        if (bytes <= 0)
            break;
        pending.append(buffer, static_cast<std::size_t>(bytes));

        std::size_t pos;
        while ((pos = pending.find('\n')) != std::string::npos)
        {
            std::string line = pending.substr(0, pos);
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            pending.erase(0, pos + 1);

            if (name.empty())
            {
                name = line.empty() ? "Anonymous" : line;
                std::cout << "[" << name << " joined]" << std::endl;
                broadcast(client, "[" + name + " joined]");
            }
            else
            {
                std::cout << name << ": " << line << std::endl;
                broadcast(client, name + ": " + line);
            }
        }
    }

    {
        std::lock_guard<std::mutex> lock(clientsMutex);
        clients.erase(std::remove(clients.begin(), clients.end(), client), clients.end());
    }
    if (!name.empty())
    {
        std::cout << "[" << name << " left]" << std::endl;
        broadcast(client, "[" + name + " left]");
    }
    closeSocket(client);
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
    setReuseAddr(sock);

    uint16_t port = 12345;
    const char* ip = "127.0.0.1"; // для других компьютеров: "0.0.0.0"

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    inet_pton(AF_INET, ip, &address.sin_addr);

    if (bind(sock, reinterpret_cast<sockaddr*>(&address), sizeof(sockaddr_in)) != 0)
    {
        std::cerr << "Could not bind socket to address: " << lastError() << std::endl;
        closeSocket(sock);
        return 1;
    }

    if (listen(sock, 10) != 0)
    {
        std::cerr << "Could not listen socket: " << lastError() << std::endl;
        closeSocket(sock);
        return 1;
    }

    std::cout << "Started server (threads) on " << ip << ":" << port << "!" << std::endl;

    while (true)
    {
        socket_t client = accept(sock, nullptr, nullptr);
        if (client == INVALID_SOCKET)
        {
            std::cerr << "Could not accept client: " << lastError() << std::endl;
            continue;
        }

        {
            std::lock_guard<std::mutex> lock(clientsMutex);
            clients.push_back(client);
        }
        std::thread(handleClient, client).detach();
    }

    closeSocket(sock);
    return 0;
}
