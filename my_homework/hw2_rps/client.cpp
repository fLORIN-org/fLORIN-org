// ДЗ №2: клиент игры "Камень-ножницы-бумага"
#include <cctype>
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

        // Выбор жеста
        char gesture = 0;
        while (gesture == 0)
        {
            std::cout << "Your choice: (R)ock, (S)cissors, (P)aper: " << std::flush;
            std::string line;
            if (!std::getline(std::cin, line))
                return 1;
            if (!line.empty())
            {
                char c = static_cast<char>(std::toupper(static_cast<unsigned char>(line[0])));
                if (c == 'R' || c == 'S' || c == 'P')
                    gesture = c;
            }
        }

        net::TcpClient client;
        client.connect(full.substr(0, colon), static_cast<std::uint16_t>(std::stoi(full.substr(colon + 1))));

        client.send(std::string(1, gesture));            // отправляем выбор
        std::cout << "Waiting for the opponent..." << std::endl;

        std::string result = client.receive();           // ждем состояние игрока
        std::cout << "Result: " << result << std::endl;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
