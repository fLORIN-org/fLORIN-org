#pragma once
// ДЗ №1: базовый класс TcpSocket (RAII над сокетом Беркли).
// В интерфейсе нет указателей, C-строк и препроцессорных директив.
#include <cstddef>
#include <cstdint>
#include <string>

namespace net
{
    class TcpSocket
    {
    public:
        TcpSocket();                                   // создает сокет
        ~TcpSocket();                                  // закрывает сокет (RAII)

        TcpSocket(const TcpSocket&) = delete;          // сокет нельзя копировать
        TcpSocket& operator=(const TcpSocket&) = delete;
        TcpSocket(TcpSocket&& other) noexcept;         // но можно передавать во владение
        TcpSocket& operator=(TcpSocket&& other) noexcept;

        void connect(const std::string& address, std::uint16_t port);
        void bind(const std::string& address, std::uint16_t port);
        void listen(int backlog = 16);
        TcpSocket accept();

        void send(const std::string& data);                    // отправляет все данные
        std::string receive(std::size_t maxSize = 1024);       // пустая строка = соединение закрыто

        bool isValid() const;
        void close();

    private:
        TcpSocket(std::intptr_t handle, bool adopt);   // для accept()
        std::intptr_t handle_;
    };
}
