#pragma once
#include "TcpSocket.hpp"

namespace net
{
    // Приватное наследование + using: наружу только то, что нужно клиенту
    class TcpClient : private TcpSocket
    {
    public:
        using TcpSocket::connect;
        using TcpSocket::send;
        using TcpSocket::receive;
        using TcpSocket::isValid;
        using TcpSocket::close;
    };
}
