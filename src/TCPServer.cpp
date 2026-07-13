#include "TCPServer.h"
#include "CommandParser.h"
#include <iostream>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <cstring>

#define MAX_EVENTS 64

namespace RedisClone {

TCPServer::TCPServer(int port, LRUCache& cache, AOFManager& aof)
    : port_(port), serverSocket_(-1), epollFd_(-1), isRunning_(false), 
      cache_(cache), aof_(aof) {}

TCPServer::~TCPServer() {
    stop();
}

void TCPServer::setNonBlocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags == -1) return;
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

void TCPServer::start() {
    serverSocket_ = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket_ == -1) {
        std::cerr << "Failed to create socket." << std::endl;
        return;
    }

    int opt = 1;
    setsockopt(serverSocket_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    setNonBlocking(serverSocket_);

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(port_);

    if (bind(serverSocket_, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        std::cerr << "Failed to bind to port " << port_ << std::endl;
        return;
    }

    if (listen(serverSocket_, SOMAXCONN) < 0) {
        std::cerr << "Failed to listen." << std::endl;
        return;
    }

    // Create epoll instance
    epollFd_ = epoll_create1(0);
    if (epollFd_ == -1) {
        std::cerr << "Failed to create epoll." << std::endl;
        return;
    }

    // Register server socket with epoll
    struct epoll_event event{};
    event.events = EPOLLIN;
    event.data.fd = serverSocket_;
    if (epoll_ctl(epollFd_, EPOLL_CTL_ADD, serverSocket_, &event) == -1) {
        std::cerr << "Failed to add server socket to epoll." << std::endl;
        return;
    }

    isRunning_ = true;
    std::cout << "Single-Threaded Epoll Server listening on port " << port_ << "..." << std::endl;

    struct epoll_event events[MAX_EVENTS];

    while (isRunning_) {
        // Evict expired keys and get the time until the next expiration
        int nextTimeout = cache_.evictExpired();

        // If nextTimeout is -1 (heap empty), we can block indefinitely (-1 in epoll).
        // Otherwise, sleep up to nextTimeout milliseconds.
        int timeoutMs = (nextTimeout == -1) ? -1 : nextTimeout;
        
        // Safety clamp in case of weird math
        if (timeoutMs < -1) timeoutMs = 0;

        int numEvents = epoll_wait(epollFd_, events, MAX_EVENTS, timeoutMs);
        
        if (numEvents == -1) {
            if (isRunning_) std::cerr << "epoll_wait error" << std::endl;
            break;
        }

        for (int i = 0; i < numEvents; ++i) {
            int fd = events[i].data.fd;

            if (fd == serverSocket_) {
                // New client connecting
                acceptConnection();
            } else {
                // Existing client sending data or disconnecting
                if (events[i].events & EPOLLERR || events[i].events & EPOLLHUP || !(events[i].events & EPOLLIN)) {
                    closeClient(fd);
                } else {
                    readFromClient(fd);
                }
            }
        }
    }
}

void TCPServer::acceptConnection() {
    while (true) {
        sockaddr_in clientAddr{};
        socklen_t clientLen = sizeof(clientAddr);
        int clientSocket = accept(serverSocket_, (struct sockaddr*)&clientAddr, &clientLen);
        
        if (clientSocket == -1) {
            // We have accepted all pending connections
            break;
        }

        setNonBlocking(clientSocket);

        struct epoll_event event{};
        event.events = EPOLLIN | EPOLLET; // Edge-triggered
        event.data.fd = clientSocket;
        epoll_ctl(epollFd_, EPOLL_CTL_ADD, clientSocket, &event);
        
        clientBuffers_[clientSocket] = "";
    }
}

void TCPServer::readFromClient(int clientSocket) {
    char buffer[1024];
    while (true) {
        ssize_t bytesRead = read(clientSocket, buffer, sizeof(buffer) - 1);
        
        if (bytesRead == -1) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // We have read all available data for now
                break;
            } else {
                // Read error
                closeClient(clientSocket);
                return;
            }
        } else if (bytesRead == 0) {
            // Client closed connection
            closeClient(clientSocket);
            return;
        }

        buffer[bytesRead] = '\0';
        clientBuffers_[clientSocket] += buffer;
        
        // Pipelining Optimization: Accumulate all responses before writing
        std::string bulkResponse;
        
        // Process full commands separated by newlines
        size_t pos;
        while ((pos = clientBuffers_[clientSocket].find('\n')) != std::string::npos) {
            std::string input = clientBuffers_[clientSocket].substr(0, pos);
            clientBuffers_[clientSocket].erase(0, pos + 1);
            
            while (!input.empty() && (input.back() == '\r')) {
                input.pop_back();
            }

            if (input.empty()) continue;

            ParsedCommand cmd = CommandParser::parse(input);
            std::string response;

            if (!cmd.isValid) {
                response = cmd.errorMessage + "\n";
            } else {
                switch (cmd.type) {
                    case CommandType::SET:
                        cache_.set(cmd.key, cmd.value, cmd.expiresInSeconds);
                        aof_.writeCommand(input + "\n");
                        response = "OK\n";
                        break;
                    case CommandType::GET: {
                        auto val = cache_.get(cmd.key);
                        if (val.has_value()) {
                            response = "\"" + val.value() + "\"\n";
                        } else {
                            response = "(nil)\n";
                        }
                        break;
                    }
                    case CommandType::DEL: {
                        bool deleted = cache_.del(cmd.key);
                        if (deleted) {
                            aof_.writeCommand(input + "\n");
                            response = "(integer) 1\n";
                        } else {
                            response = "(integer) 0\n";
                        }
                        break;
                    }
                    default:
                        response = "ERR unknown command\n";
                        break;
                }
            }
            
            bulkResponse += response;
        }

        // Write all accumulated responses to the client at once
        if (!bulkResponse.empty()) {
            write(clientSocket, bulkResponse.c_str(), bulkResponse.length());
        }
    }
}

void TCPServer::closeClient(int clientSocket) {
    epoll_ctl(epollFd_, EPOLL_CTL_DEL, clientSocket, nullptr);
    close(clientSocket);
    clientBuffers_.erase(clientSocket);
}

void TCPServer::stop() {
    isRunning_ = false;
    if (serverSocket_ != -1) {
        close(serverSocket_);
        serverSocket_ = -1;
    }
    if (epollFd_ != -1) {
        close(epollFd_);
        epollFd_ = -1;
    }
}

} // namespace RedisClone
