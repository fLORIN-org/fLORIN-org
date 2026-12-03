#pragma once
#include "TcpSocket.hpp"

namespace net
{
    // Приватное наследование + using: наружу только то, что нужно серверу
    class TcpServer : private TcpSocket
    {
    public:
        using TcpSocket::bind;
        using TcpSocket::listen;
        using TcpSocket::accept;   // возвращает TcpSocket подключенного клиента
        using TcpSocket::isValid;
        using TcpSocket::close;

        // bind + listen одной командой
        void start(const std::string& address, std::uint16_t port, int backlog = 16)
        {
            bind(address, port);
            listen(backlog);
        }
    };
}
