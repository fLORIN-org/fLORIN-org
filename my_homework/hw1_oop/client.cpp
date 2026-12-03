// ДЗ №1: клиент на классе TcpClient
#include <iostream>
#include <string>
#include "net/TcpClient.hpp"
#include "net/Console.hpp"

int main()
{
    net::setupConsole();
    try
    {
        std::cout << "Enter server address [xxx.xxx.xxx.xxx:ppppp]:" << std::endl;
        std::string full;
        std::getline(std::cin, full);
        const std::size_t colon = full.find(':');
        if (colon == std::string::npos)
        {
            std::cerr << "Wrong address format!" << std::endl;
            return 1;
        }

        net::TcpClient client;
        client.connect(full.substr(0, colon), static_cast<std::uint16_t>(std::stoi(full.substr(colon + 1))));

        std::cout << "Connected! Type messages (Ctrl+D / Ctrl+Z to exit):" << std::endl;
        std::string line;
        while (std::getline(std::cin, line))
        {
            if (line.empty())
                continue;
            client.send(line);
            std::string answer = client.receive();
            if (answer.empty())
            {
                std::cout << "Server closed connection." << std::endl;
                break;
            }
            std::cout << answer << std::endl;
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
