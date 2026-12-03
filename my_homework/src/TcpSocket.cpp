#include "net/TcpSocket.hpp"
#include "net/Console.hpp"

#include <cerrno>
#include <cstring>
#include <stdexcept>

#ifdef _WIN32
    #define WIN32_LEAN_AND_MEAN
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #include <windows.h>
    using native_socket = SOCKET;
    static const int kSendFlags = 0;
    static std::string lastError() { return "WSA error " + std::to_string(WSAGetLastError()); }
    static void closeNative(native_socket s) { closesocket(s); }
    namespace
    {
        struct WinsockInit
        {
            WinsockInit() { WSADATA d; WSAStartup(MAKEWORD(2, 2), &d); }
            ~WinsockInit() { WSACleanup(); }
        };
        void ensureInit() { static WinsockInit init; }
    }
#else
    #include <sys/socket.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    using native_socket = int;
    static const native_socket INVALID_SOCKET = -1;
    static const int kSendFlags = MSG_NOSIGNAL;
    static std::string lastError() { return std::strerror(errno); }
    static void closeNative(native_socket s) { ::close(s); }
    namespace { void ensureInit() {} }
#endif

namespace net
{
    namespace
    {
        const std::intptr_t kInvalid = -1;

        native_socket toNative(std::intptr_t h) { return static_cast<native_socket>(h); }

        sockaddr_in makeAddress(const std::string& ip, std::uint16_t port)
        {
            sockaddr_in addr{};
            addr.sin_family = AF_INET;
            addr.sin_port = htons(port);
            if (inet_pton(AF_INET, ip.c_str(), &addr.sin_addr) != 1)
                throw std::runtime_error("Invalid IP address: " + ip);
            return addr;
        }
    }

    TcpSocket::TcpSocket() : handle_(kInvalid)
    {
        ensureInit();
        native_socket s = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (s == INVALID_SOCKET)
            throw std::runtime_error("Could not create socket: " + lastError());
        handle_ = static_cast<std::intptr_t>(s);
    }

    TcpSocket::TcpSocket(std::intptr_t handle, bool) : handle_(handle) {}

    TcpSocket::~TcpSocket() { close(); }

    TcpSocket::TcpSocket(TcpSocket&& other) noexcept : handle_(other.handle_)
    {
        other.handle_ = kInvalid;
    }

    TcpSocket& TcpSocket::operator=(TcpSocket&& other) noexcept
    {
        if (this != &other)
        {
            close();
            handle_ = other.handle_;
            other.handle_ = kInvalid;
        }
        return *this;
    }

    void TcpSocket::connect(const std::string& address, std::uint16_t port)
    {
        sockaddr_in addr = makeAddress(address, port);
        if (::connect(toNative(handle_), reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0)
            throw std::runtime_error("Could not connect to " + address + ":" + std::to_string(port) + ": " + lastError());
    }

    void TcpSocket::bind(const std::string& address, std::uint16_t port)
    {
#ifndef _WIN32
        int opt = 1;   // чтобы порт можно было сразу переиспользовать после перезапуска
        setsockopt(toNative(handle_), SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
#endif
        sockaddr_in addr = makeAddress(address, port);
        if (::bind(toNative(handle_), reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0)
            throw std::runtime_error("Could not bind socket: " + lastError());
    }

    void TcpSocket::listen(int backlog)
    {
        if (::listen(toNative(handle_), backlog) != 0)
            throw std::runtime_error("Could not listen socket: " + lastError());
    }

    TcpSocket TcpSocket::accept()
    {
        native_socket client = ::accept(toNative(handle_), nullptr, nullptr);
        if (client == INVALID_SOCKET)
            throw std::runtime_error("Could not accept client: " + lastError());
        return TcpSocket(static_cast<std::intptr_t>(client), true);
    }

    void TcpSocket::send(const std::string& data)
    {
        std::size_t sent = 0;
        while (sent < data.size())
        {
            int n = static_cast<int>(::send(toNative(handle_), data.data() + sent,
                                            static_cast<int>(data.size() - sent), kSendFlags));
            if (n <= 0)
                throw std::runtime_error("Could not send data: " + lastError());
            sent += static_cast<std::size_t>(n);
        }
    }

    std::string TcpSocket::receive(std::size_t maxSize)
    {
        std::string buffer(maxSize, '\0');
        int n = static_cast<int>(::recv(toNative(handle_), &buffer[0], static_cast<int>(maxSize), 0));
        if (n < 0)
            throw std::runtime_error("Could not receive data: " + lastError());
        buffer.resize(static_cast<std::size_t>(n));
        return buffer;
    }

    bool TcpSocket::isValid() const { return handle_ != kInvalid; }

    void TcpSocket::close()
    {
        if (handle_ != kInvalid)
        {
            closeNative(toNative(handle_));
            handle_ = kInvalid;
        }
    }

    void setupConsole()
    {
#ifdef _WIN32
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleCP(CP_UTF8);
#endif
    }
}
