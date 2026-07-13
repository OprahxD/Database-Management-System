#pragma once

#include <string>
#include <unordered_map>
#include "LRUCache.h"
#include "AOFManager.h"

namespace RedisClone {

class TCPServer {
public:
    TCPServer(int port, LRUCache& cache, AOFManager& aof);
    ~TCPServer();

    // Starts the epoll event loop
    void start();
    void stop();

private:
    int port_;
    int serverSocket_;
    int epollFd_;
    bool isRunning_;
    
    LRUCache& cache_;
    AOFManager& aof_;

    // To handle partial reads, we map client socket FDs to their current input buffer
    std::unordered_map<int, std::string> clientBuffers_;

    // Set a file descriptor to non-blocking mode
    void setNonBlocking(int fd);

    // Event handlers
    void acceptConnection();
    void readFromClient(int clientSocket);
    void closeClient(int clientSocket);
};

} // namespace RedisClone
