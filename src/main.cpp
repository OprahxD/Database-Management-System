#include <iostream>
#include "LRUCache.h"
#include "AOFManager.h"
#include "TCPServer.h"

using namespace RedisClone;

int main(int argc, char* argv[]) {
    int port = 6379;
    
    // Optional: allow passing a custom port via command line
    if (argc > 1) {
        port = std::stoi(argv[1]);
    }

    // 1. Initialize the Core Components
    LRUCache cache(1000); 
    AOFManager aof("dump.aof");

    // 2. Restore state from disk
    aof.restore(cache);

    // 3. Initialize and Start the TCP Server
    TCPServer server(port, cache, aof);
    
    // This will block the main thread indefinitely while the ThreadPool handles clients
    server.start();

    return 0;
}
