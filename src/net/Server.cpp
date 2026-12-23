#include "Server.h"
#include <iostream>
#include <algorithm>

#ifdef _WIN32
    #pragma comment(lib, "ws2_32.lib")
    #define INVALID_SOCK INVALID_SOCKET
    #define SOCK_ERROR SOCKET_ERROR
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <unistd.h>
    #include <fcntl.h>
    #include <cerrno>
    #define INVALID_SOCK (-1)
    #define SOCK_ERROR (-1)
#endif

Server::Server(uint16_t port) : port(port), listenSocket(INVALID_SOCK) {}

Server::~Server() {
    stop();
}

void Server::setNonBlocking(SocketType sock) {
#ifdef _WIN32
    u_long mode = 1;
    ioctlsocket(sock, FIONBIO, &mode);
#else
    int flags = fcntl(sock, F_GETFL, 0);
    if (flags != -1) {
        fcntl(sock, F_SETFL, flags | O_NONBLOCK);
    }
#endif
}

void Server::closeSocket(SocketType sock) {
    if (sock == INVALID_SOCK) return;
#ifdef _WIN32
    closesocket(sock);
#else
    close(sock);
#endif
}

bool Server::start() {
#ifdef __EMSCRIPTEN__
    return false;
#else
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "[Server] WSAStartup failed.\n";
        return false;
    }
#endif

    listenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSocket == INVALID_SOCK) {
        std::cerr << "[Server] Failed to create socket.\n";
        return false;
    }

    int opt = 1;
    setsockopt(listenSocket, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);

    if (bind(listenSocket, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCK_ERROR) {
        std::cerr << "[Server] Bind failed on port " << port << ".\n";
        closeSocket(listenSocket);
        listenSocket = INVALID_SOCK;
        return false;
    }

    if (listen(listenSocket, SOMAXCONN) == SOCK_ERROR) {
        std::cerr << "[Server] Listen failed.\n";
        closeSocket(listenSocket);
        listenSocket = INVALID_SOCK;
        return false;
    }

    setNonBlocking(listenSocket);
    running = true;
    std::cout << "[Server] Started listening on port " << port << " (0.0.12a-dev1)\n";
    return true;
#endif
}

void Server::stop() {
#ifndef __EMSCRIPTEN__
    if (!running) return;

    for (auto& client : clients) {
        closeSocket(client.socket);
    }
    clients.clear();

    closeSocket(listenSocket);
    listenSocket = INVALID_SOCK;
    running = false;

#ifdef _WIN32
    WSACleanup();
#endif
#endif
}

void Server::tick() {
#ifndef __EMSCRIPTEN__
    if (!running) return;

    // 1. Accept pending client connections
    while (true) {
        sockaddr_in clientAddr{};
        socklen_t addrLen = sizeof(clientAddr);
        SocketType clientSock = accept(listenSocket, reinterpret_cast<sockaddr*>(&clientAddr), &addrLen);
        if (clientSock == INVALID_SOCK) {
            break;
        }

        setNonBlocking(clientSock);
        clients.push_back({ clientSock, "" });
        std::cout << "[Server] Client connected.\n";

        std::string welcome = "Welcome to Bloxcraft 0.0.11a!\n";
        send(clientSock, welcome.c_str(), static_cast<int>(welcome.size()), 0);
        broadcast("Player joined the game.\n");
    }

    // 2. Poll incoming messages from connected clients
    char buf[512];
    for (size_t i = 0; i < clients.size(); ) {
        int bytesRead = recv(clients[i].socket, buf, sizeof(buf) - 1, 0);
        if (bytesRead > 0) {
            buf[bytesRead] = '\0';
            clients[i].recvBuffer += buf;

            size_t pos;
            while ((pos = clients[i].recvBuffer.find('\n')) != std::string::npos) {
                std::string msg = clients[i].recvBuffer.substr(0, pos);
                clients[i].recvBuffer.erase(0, pos + 1);
                if (!msg.empty()) {
                    std::cout << "[Client] " << msg << "\n";
                    broadcast(msg + "\n");
                }
            }
            i++;
        } else if (bytesRead == 0) {
            std::cout << "[Server] Client disconnected.\n";
            closeSocket(clients[i].socket);
            clients.erase(clients.begin() + i);
            broadcast("Player left the game.\n");
        } else {
            // Check if error is simply EWOULDBLOCK / EAGAIN
#ifdef _WIN32
            int err = WSAGetLastError();
            bool wouldBlock = (err == WSAEWOULDBLOCK);
#else
            bool wouldBlock = (errno == EWOULDBLOCK || errno == EAGAIN);
#endif
            if (wouldBlock) {
                i++;
            } else {
                closeSocket(clients[i].socket);
                clients.erase(clients.begin() + i);
            }
        }
    }
#endif
}

void Server::broadcast(const std::string& message) {
#ifndef __EMSCRIPTEN__
    for (const auto& client : clients) {
        send(client.socket, message.c_str(), static_cast<int>(message.size()), 0);
    }
#endif
}
