#ifndef COMMAND_H
#define COMMAND_H

#include <string>
#include <vector>
#include "Database.h"

class Command {
public:
    Command(Database& db);
    ~Command();

    // 解析 HTTP 查询字符串中的命令
    std::string executeHttpCommand(const std::string& query_string);

    // 解析 Redis 协议命令（用于 AOF）
    std::string executeRedisProtocol(const std::string& command);

    // 解析简单命令行格式
    std::string executeCommand(const std::vector<std::string>& args);

    // 将命令转换为 AOF 格式
    std::string toAofFormat(const std::vector<std::string>& args);

private:
    Database& db_;

    // 辅助函数：将字符串转换为大写
    std::string toUpper(const std::string& str);

    // 辅助函数：分割字符串
    std::vector<std::string> split(const std::string& str, char delimiter);

public:
    // 辅助函数：URL 解码
    std::string urlDecode(const std::string& str);
};

#endif // COMMAND_H
