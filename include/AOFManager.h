#pragma once

#include <string>
#include <fstream>
#include <mutex>
#include "LRUCache.h"

namespace RedisClone {

class AOFManager {
public:
    // Initializes the manager and opens the append-only file for writing.
    // If the file does not exist, it will be created.
    explicit AOFManager(const std::string& filepath = "dump.aof");

    // Destructor closes the file stream safely.
    ~AOFManager();

    // Appends a raw command string to the AOF. Thread-safe.
    void writeCommand(const std::string& cmd);

    // Reads the AOF line-by-line and reconstructs the state of the LRUCache.
    // This is typically called exactly once during server startup.
    void restore(LRUCache& cache) const;

private:
    std::string filepath_;
    std::ofstream fileStream_;
};

} // namespace RedisClone
