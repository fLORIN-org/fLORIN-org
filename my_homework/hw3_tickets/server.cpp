// ДЗ №3: сервер приема заявок. Выводит заявку в консоль и дописывает ее в файл tickets.txt
#include <fstream>
#include <iostream>
#include <string>
#include "Ticket.hpp"
#include "net/TcpServer.hpp"
#include "net/Console.hpp"

int main()
{
    net::setupConsole();
    try
    {
        net::TcpServer server;
        server.start("127.0.0.1", 12345);
        std::cout << "Ticket server started on 127.0.0.1:12345" << std::endl;

        int counter = 0;
        while (true)
        {
            net::TcpSocket client = server.accept();

            // читаем, пока клиент не закроет соединение
            std::string data;
            while (true)
            {
                std::string chunk = client.receive();
                if (chunk.empty())
                    break;
                data += chunk;
            }

            try
            {
                Ticket ticket = Ticket::deserialize(data);   // десериализация
                ++counter;

                std::string text = "=== Ticket #" + std::to_string(counter) + " ===\n" + ticket.toText() + "\n";
                std::cout << text << std::flush;

                std::ofstream file("tickets.txt", std::ios::app);   // дополнительно: вывод в файл
                file << text;
            }
            catch (const std::exception& e)
            {
                std::cerr << "Bad ticket received: " << e.what() << std::endl;
            }
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
