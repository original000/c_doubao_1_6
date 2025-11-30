#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H

#include <string>
#include <thread>
#include "Command.h"
#include "AofPersistence.h"

class HttpServer {
public:
    HttpServer(Command& cmd, AofPersistence& aof, int port = 8080);
    ~HttpServer();

    // 启动服务器
    bool start();

    // 停止服务器
    void stop();

private:
    Command& cmd_;
    AofPersistence& aof_;
    int port_;
    std::thread server_thread_;
    bool running_;

    // 服务器线程函数
    void run();

    // 处理客户端连接
    void handleConnection(int client_socket);

    // 解析 HTTP 请求
    std::string parseHttpRequest(const std::string& request);
};

#endif // HTTP_SERVER_H
