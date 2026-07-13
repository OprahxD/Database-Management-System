#include "CommandParser.h"
#include <sstream>
#include <algorithm>
#include <cctype>

namespace RedisClone {

// Helper function to convert a string to uppercase (to handle "set" or "SET" equally)
static void toUpperCase(std::string& str) {
    std::transform(str.begin(), str.end(), str.begin(),
                   [](unsigned char c){ return std::toupper(c); });
}

ParsedCommand CommandParser::parse(const std::string& rawInput) {
    ParsedCommand result;
    result.isValid = false;

    if (rawInput.empty()) {
        result.errorMessage = "Empty command";
        return result;
    }

    std::istringstream stream(rawInput);
    std::string commandStr;
    
    // Extract the first word (the command)
    if (!(stream >> commandStr)) {
        result.errorMessage = "Invalid command format";
        return result;
    }

    toUpperCase(commandStr);

    if (commandStr == "SET") {
        result.type = CommandType::SET;
        if (stream >> result.key) {
            std::string tempValue;
            if (stream >> result.value) {
                // Keep reading until we either hit the end, or hit "EX" / "ex"
                while (stream >> tempValue) {
                    std::string upperTemp = tempValue;
                    toUpperCase(upperTemp);
                    
                    if (upperTemp == "EX") {
                        // Found the EX flag, next token must be the seconds
                        if (stream >> result.expiresInSeconds) {
                            result.isValid = true;
                        } else {
                            result.errorMessage = "ERR syntax error";
                            result.isValid = false;
                        }
                        // We break because EX should be the end of the command
                        break;
                    } else {
                        // It's just more of the value string
                        result.value += " " + tempValue;
                    }
                }
                // If we finished reading and never saw EX, it's valid too
                if (result.errorMessage.empty()) {
                    result.isValid = true;
                }
            } else {
                result.errorMessage = "ERR wrong number of arguments for 'set' command";
            }
        } else {
            result.errorMessage = "ERR wrong number of arguments for 'set' command";
        }

    } else if (commandStr == "GET") {
        result.type = CommandType::GET;
        if (stream >> result.key) {
            // Check if extra arguments were accidentally passed to GET
            std::string extra;
            if (stream >> extra) {
                result.errorMessage = "ERR wrong number of arguments for 'get' command";
            } else {
                result.isValid = true;
            }
        } else {
            result.errorMessage = "ERR wrong number of arguments for 'get' command";
        }

    } else if (commandStr == "DEL") {
        result.type = CommandType::DEL;
        if (stream >> result.key) {
            // Check if extra arguments were accidentally passed to DEL
            std::string extra;
            if (stream >> extra) {
                result.errorMessage = "ERR wrong number of arguments for 'del' command";
            } else {
                result.isValid = true;
            }
        } else {
            result.errorMessage = "ERR wrong number of arguments for 'del' command";
        }

    } else {
        result.type = CommandType::UNKNOWN;
        result.errorMessage = "ERR unknown command '" + commandStr + "'";
    }

    return result;
}

} // namespace RedisClone
