#pragma once
#include <string>
#include <vector>
#include <cstdint>

#ifdef _WIN32
    #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
    #define NOMINMAX
    #endif
    #include <winsock2.h>
    #include <ws2tcpip.h>
    using SocketType = SOCKET;
#else
using SocketType = int;
#endif


struct ClientConnection {
    SocketType socket;
    std::string recvBuffer;
};

class Server {
public:
    Server(uint16_t port = 25565);
    ~Server();

    bool start();
    void stop();
    void tick();
    void broadcast(const std::string& message);
    bool isRunning() const { return running; }

private:
    uint16_t port;
    SocketType listenSocket;
    bool running = false;
    std::vector<ClientConnection> clients;

    void setNonBlocking(SocketType sock);
    void closeSocket(SocketType sock);
};
