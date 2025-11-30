#include "Command.h"
#include <iostream>
#include <algorithm>
#include <cctype>
#include <sstream>

Command::Command(Database& db) : db_(db) {
}

Command::~Command() {
}

std::string Command::toUpper(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(), 
                   [](unsigned char c){ return std::toupper(c); });
    return result;
}

std::vector<std::string> Command::split(const std::string& str, char delimiter) {
    std::vector<std::string> tokens;
    std::string token;
    std::istringstream tokenStream(str);
    while (std::getline(tokenStream, token, delimiter)) {
        tokens.push_back(token);
    }
    return tokens;
}

std::string Command::urlDecode(const std::string& str) {
    std::string result;
    char ch;
    int i, ii;
    for (i = 0; i < str.length(); i++) {
        if (str[i] == '%') {
            if (i + 2 < str.length()) {
                sscanf(str.substr(i + 1, 2).c_str(), "%x", &ii);
                ch = static_cast<char>(ii);
                result += ch;
                i += 2;
            }
        } else if (str[i] == '+') {
            result += ' ';
        } else {
            result += str[i];
        }
    }
    return result;
}

std::string Command::executeHttpCommand(const std::string& query_string) {
    // 解析查询字符串，提取 cmd 参数
    size_t cmd_pos = query_string.find("cmd=");
    if (cmd_pos == std::string::npos) {
        return "Error: Missing cmd parameter";
    }

    std::string cmd_value = query_string.substr(cmd_pos + 4);
    // 移除可能的其他参数
    size_t amp_pos = cmd_value.find('&');
    if (amp_pos != std::string::npos) {
        cmd_value = cmd_value.substr(0, amp_pos);
    }

    // URL 解码
    std::string decoded_cmd = urlDecode(cmd_value);

    // 分割命令参数
    std::vector<std::string> args = split(decoded_cmd, ' ');
    if (args.empty()) {
        return "Error: Empty command";
    }

    // 执行命令
    return executeCommand(args);
}

std::string Command::executeRedisProtocol(const std::string& command) {
    // 简化版的 Redis 协议解析
    // 对于 AOF 文件，我们直接使用简单的命令格式
    std::vector<std::string> args = split(command, ' ');
    return executeCommand(args);
}

std::string Command::executeCommand(const std::vector<std::string>& args) {
    if (args.empty()) {
        return "Error: Empty command";
    }

    std::string command = toUpper(args[0]);

    if (command == "SET") {
        if (args.size() < 3) {
            return "Error: SET requires key and value";
        }

        int expiry = 0;
        // 检查是否有 EX 参数
        if (args.size() >= 5 && toUpper(args[3]) == "EX") {
            try {
                expiry = std::stoi(args[4]);
            } catch (...) {
                return "Error: Invalid expiry time";
            }
        }

        // 创建字符串类型的值
        Value value(args[2]);
        bool success = db_.set(args[1], value, expiry);
        return success ? "OK" : "Error: Failed to set value";

    } else if (command == "GET") {
        if (args.size() < 2) {
            return "Error: GET requires key";
        }

        Value result;
        if (db_.get(args[1], result)) {
            if (result.type == TYPE_STRING) {
                return result.string_value;
            } else {
                return "Error: Key exists but is not a string";
            }
        } else {
            return "nil";
        }

    } else if (command == "DEL") {
        if (args.size() < 2) {
            return "Error: DEL requires key";
        }

        bool success = db_.del(args[1]);
        return success ? "1" : "0";

    } else if (command == "HSET") {
        if (args.size() < 4) {
            return "Error: HSET requires key, field and value";
        }

        bool success = db_.hset(args[1], args[2], args[3]);
        return success ? "1" : "Error: Failed to set hash field";

    } else if (command == "HGET") {
        if (args.size() < 3) {
            return "Error: HGET requires key and field";
        }

        std::string result;
        if (db_.hget(args[1], args[2], result)) {
            return result;
        } else {
            return "nil";
        }

    } else if (command == "LPUSH") {
        if (args.size() < 3) {
            return "Error: LPUSH requires key and value";
        }

        bool success = db_.lpush(args[1], args[2]);
        return success ? "1" : "Error: Failed to push to list";

    } else if (command == "LRANGE") {
        if (args.size() < 4) {
            return "Error: LRANGE requires key, start and stop";
        }

        try {
            int start = std::stoi(args[2]);
            int stop = std::stoi(args[3]);
            std::vector<std::string> result;
            if (db_.lrange(args[1], start, stop, result)) {
                std::string response = "[";
                for (size_t i = 0; i < result.size(); i++) {
                    response += "\"" + result[i] + "\"";
                    if (i < result.size() - 1) {
                        response += ", ";
                    }
                }
                response += "]";
                return response;
            } else {
                return "[]";
            }
        } catch (...) {
            return "Error: Invalid range parameters";
        }

    } else {
        return "Error: Unknown command: " + args[0];
    }
}

std::string Command::toAofFormat(const std::vector<std::string>& args) {
    // 对于 AOF 文件，我们使用简单的文本格式
    std::stringstream ss;
    for (size_t i = 0; i < args.size(); i++) {
        ss << args[i];
        if (i < args.size() - 1) {
            ss << " ";
        }
    }
    ss << "\n";
    return ss.str();
}
