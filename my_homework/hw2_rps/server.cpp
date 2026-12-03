// ДЗ №2: сервер игры "Камень-ножницы-бумага" на двух игроков.
// Жесты: R - камень, S - ножницы, P - бумага (первая буква).
#include <cctype>
#include <iostream>
#include <string>
#include "net/TcpServer.hpp"
#include "net/Console.hpp"

namespace
{
    bool isGesture(char c) { return c == 'R' || c == 'S' || c == 'P'; }

    // true, если жест a побеждает жест b
    bool beats(char a, char b)
    {
        return (a == 'R' && b == 'S') || (a == 'S' && b == 'P') || (a == 'P' && b == 'R');
    }

    std::string gestureName(char c)
    {
        switch (c)
        {
            case 'R': return "Rock";
            case 'S': return "Scissors";
            default:  return "Paper";
        }
    }

    // Читает жест игрока (первая буква ответа, в верхнем регистре); '?' если некорректно
    char readGesture(net::TcpSocket& player)
    {
        std::string data = player.receive();
        if (data.empty())
            return '?';
        return static_cast<char>(std::toupper(static_cast<unsigned char>(data[0])));
    }
}

int main()
{
    net::setupConsole();
    try
    {
        net::TcpServer server;
        server.start("127.0.0.1", 12345);
        std::cout << "Rock-Paper-Scissors server started on 127.0.0.1:12345" << std::endl;

        while (true)   // одна итерация = одна игра
        {
            std::cout << "Waiting for player 1..." << std::endl;
            net::TcpSocket player1 = server.accept();
            std::cout << "Player 1 connected. Waiting for player 2..." << std::endl;
            net::TcpSocket player2 = server.accept();
            std::cout << "Player 2 connected. Waiting for gestures..." << std::endl;

            char g1 = readGesture(player1);
            char g2 = readGesture(player2);

            if (!isGesture(g1) || !isGesture(g2))
            {
                std::cout << "Invalid gesture received, game cancelled." << std::endl;
                player1.send("ERROR: game cancelled (invalid gesture)");
                player2.send("ERROR: game cancelled (invalid gesture)");
                continue;
            }

            std::cout << "Player 1: " << gestureName(g1) << ", Player 2: " << gestureName(g2) << std::endl;

            std::string r1, r2;
            if (g1 == g2)         { r1 = "DRAW"; r2 = "DRAW"; }
            else if (beats(g1, g2)) { r1 = "WIN";  r2 = "LOSE"; }
            else                  { r1 = "LOSE"; r2 = "WIN"; }

            player1.send(r1 + " (opponent chose " + gestureName(g2) + ")");
            player2.send(r2 + " (opponent chose " + gestureName(g1) + ")");
            std::cout << "Result: player 1 - " << r1 << ", player 2 - " << r2 << std::endl;
        }   // сокеты игроков закрываются автоматически (RAII)
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
