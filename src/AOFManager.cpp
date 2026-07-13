#include "AOFManager.h"
#include "CommandParser.h"
#include <iostream>
#include <sstream>
#include <vector>

namespace RedisClone {

AOFManager::AOFManager(const std::string& filepath) : filepath_(filepath) {
    // Open the file in Append mode, creating it if it doesn't exist
    fileStream_.open(filepath_, std::ios::app | std::ios::out);
    if (!fileStream_.is_open()) {
        std::cerr << "Failed to open AOF file: " << filepath_ << std::endl;
    }
}

AOFManager::~AOFManager() {
    if (fileStream_.is_open()) {
        fileStream_.close();
    }
}

void AOFManager::writeCommand(const std::string& cmd) {
    if (!fileStream_.is_open()) return;

    // Append the command to the file
    // We rely on the OS to lazily flush this to disk, maximizing CPU throughput.
    fileStream_ << cmd;
}

void AOFManager::restore(LRUCache& cache) const {
    std::ifstream inFile(filepath_);
    if (!inFile.is_open()) {
        std::cout << "No existing AOF found at " << filepath_ << ". Starting fresh." << std::endl;
        return;
    }

    std::cout << "Restoring from AOF..." << std::endl;
    
    std::string line;
    while (std::getline(inFile, line)) {
        if (line.empty()) continue;

        ParsedCommand cmd = CommandParser::parse(line);
        if (!cmd.isValid) continue;

        if (cmd.type == CommandType::SET) {
            cache.set(cmd.key, cmd.value, cmd.expiresInSeconds);
        } else if (cmd.type == CommandType::DEL) {
            cache.del(cmd.key);
        }
    }

    std::cout << "AOF restoration complete. Loaded " << cache.size() << " keys." << std::endl;
}

} // namespace RedisClone
