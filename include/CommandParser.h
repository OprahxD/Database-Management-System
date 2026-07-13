#pragma once

#include <string>
#include <vector>

namespace RedisClone {

// Defines the types of commands our database supports.
enum class CommandType {
    SET,
    GET,
    DEL,
    UNKNOWN
};

// A structured object representing a parsed command.
struct ParsedCommand {
    CommandType type;
    std::string key;
    std::string value; // Only used for SET commands
    int expiresInSeconds = 0; // Only used for SET ... EX commands
    
    // A helpful flag for the caller to know if the parsing failed
    bool isValid = false; 
    std::string errorMessage;
};

class CommandParser {
public:
    // Takes a raw string like "SET mykey 123" and converts it into a ParsedCommand.
    static ParsedCommand parse(const std::string& rawInput);
};

} // namespace RedisClone
