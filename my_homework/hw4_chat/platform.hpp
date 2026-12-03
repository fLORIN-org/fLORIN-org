#pragma once
// Небольшая прослойка, чтобы чат собирался и на Windows (Winsock), и на Linux (сокеты Беркли).
#include <cerrno>
#include <cstring>
#include <string>

#ifdef _WIN32
    #define WIN32_LEAN_AND_MEAN
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #include <windows.h>

    using socket_t = SOCKET;
    using poll_t = WSAPOLLFD;

    struct NetInit   // WSAStartup / WSACleanup
    {
        NetInit() { WSADATA d; WSAStartup(MAKEWORD(2, 2), &d); SetConsoleOutputCP(CP_UTF8); SetConsoleCP(CP_UTF8); }
        ~NetInit() { WSACleanup(); }
    };

    inline int pollSockets(poll_t* fds, std::size_t n) { return WSAPoll(fds, static_cast<ULONG>(n), -1); }
    inline void closeSocket(socket_t s) { closesocket(s); }
    inline void shutdownSocket(socket_t s) { shutdown(s, SD_BOTH); }
    inline std::string lastError() { return "WSA error " + std::to_string(WSAGetLastError()); }
    inline bool wasInterrupted() { return false; }
    inline void setReuseAddr(socket_t) {}
    inline long long recvSome(socket_t s, char* buf, std::size_t n) { return ::recv(s, buf, static_cast<int>(n), 0); }
    inline long long sendSome(socket_t s, const char* buf, std::size_t n) { return ::send(s, buf, static_cast<int>(n), 0); }
#else
    #include <sys/socket.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #include <poll.h>

    using socket_t = int;
    using poll_t = pollfd;
    const socket_t INVALID_SOCKET = -1;

    struct NetInit { NetInit() {} };

    inline int pollSockets(poll_t* fds, std::size_t n) { return poll(fds, n, -1); }
    inline void closeSocket(socket_t s) { ::close(s); }
    inline void shutdownSocket(socket_t s) { shutdown(s, SHUT_RDWR); }
    inline std::string lastError() { return std::strerror(errno); }
    inline bool wasInterrupted() { return errno == EINTR; }
    inline void setReuseAddr(socket_t s) { int opt = 1; setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)); }
    inline long long recvSome(socket_t s, char* buf, std::size_t n) { return ::recv(s, buf, n, 0); }
    inline long long sendSome(socket_t s, const char* buf, std::size_t n) { return ::send(s, buf, n, MSG_NOSIGNAL); }
#endif

// Отправить строку целиком
inline bool sendAll(socket_t s, const std::string& data)
{
    std::size_t sent = 0;
    while (sent < data.size())
    {
        long long n = sendSome(s, data.data() + sent, data.size() - sent);
        if (n <= 0)
            return false;
        sent += static_cast<std::size_t>(n);
    }
    return true;
}
