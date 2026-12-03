// ДЗ №3: клиент подачи заявок в техподдержку
#include <iostream>
#include <string>
#include "Ticket.hpp"
#include "net/TcpClient.hpp"
#include "net/Console.hpp"

namespace
{
    std::string askLine(const std::string& prompt)
    {
        std::string line;
        while (line.empty())
        {
            std::cout << prompt << std::flush;
            if (!std::getline(std::cin, line))
                throw std::runtime_error("Input closed");
        }
        return line;
    }

    Priority askPriority()
    {
        while (true)
        {
            std::string s = askLine("Priority (1 - Low, 2 - Medium, 3 - High): ");
            if (s == "1") return Priority::Low;
            if (s == "2") return Priority::Medium;
            if (s == "3") return Priority::High;
            std::cout << "Please enter 1, 2 or 3." << std::endl;
        }
    }

    double askHours()
    {
        while (true)
        {
            std::string s = askLine("Time to fix, hours (e.g. 2.5): ");
            for (char& c : s)
                if (c == ',') c = '.';
            try
            {
                std::size_t used = 0;
                double h = std::stod(s, &used);
                if (used == s.size() && h > 0)
                    return h;
            }
            catch (const std::exception&) {}
            std::cout << "Please enter a positive number." << std::endl;
        }
    }
}

int main()
{
    net::setupConsole();
    try
    {
        std::string full = askLine("Enter server address [xxx.xxx.xxx.xxx:ppppp]: ");
        const std::size_t colon = full.find(':');
        if (colon == std::string::npos)
        {
            std::cerr << "Wrong address format!" << std::endl;
            return 1;
        }

        Ticket ticket;
        ticket.applicant = askLine("Applicant name: ");
        ticket.description = askLine("Problem description: ");
        ticket.priority = askPriority();
        ticket.hours = askHours();

        net::TcpClient client;
        client.connect(full.substr(0, colon), static_cast<std::uint16_t>(std::stoi(full.substr(colon + 1))));
        client.send(ticket.serialize());   // сериализуем и отправляем
        client.close();                    // закрытие соединения = конец заявки
        std::cout << "Ticket sent!" << std::endl;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
