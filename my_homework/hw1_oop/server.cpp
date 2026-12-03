// ДЗ №1: эхо-сервер на классах TcpServer / TcpSocket
#include <iostream>
#include "net/TcpServer.hpp"
#include "net/Console.hpp"

int main()
{
    net::setupConsole();
    try
    {
        net::TcpServer server;
        server.start("127.0.0.1", 12345);
        std::cout << "Started server on 127.0.0.1:12345!" << std::endl;

        net::TcpSocket client = server.accept();   // сокет клиента живет, пока жив объект
        std::cout << "Accepted connection!" << std::endl;

        while (true)
        {
            std::string data = client.receive();
            if (data.empty())
                break;                              // клиент отключился
            std::cout << "Received: " << data << std::endl;
            client.send("Echo: " + data);
        }
        std::cout << "Client disconnected." << std::endl;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
