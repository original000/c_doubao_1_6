#include "HttpServer.h"
#include <iostream>
#include <vector>
#include <string>
#include <algorithm>

#ifdef WINDOWS
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#define SOCKET_ERROR -1
#define INVALID_SOCKET -1
typedef int SOCKET;
#endif

HttpServer::HttpServer(Command& cmd, AofPersistence& aof, int port) 
    : cmd_(cmd), aof_(aof), port_(port), running_(false) {
}

HttpServer::~HttpServer() {
    stop();
}

bool HttpServer::start() {
#ifdef WINDOWS
    // 初始化 Winsock
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed" << std::endl;
        return false;
    }
#endif

    running_ = true;
    server_thread_ = std::thread(&HttpServer::run, this);
    return true;
}

void HttpServer::stop() {
    running_ = false;
    if (server_thread_.joinable()) {
        server_thread_.join();
    }

#ifdef WINDOWS
    WSACleanup();
#endif
}

void HttpServer::run() {
    // 创建套接字
    SOCKET server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == INVALID_SOCKET) {
        std::cerr << "Failed to create socket" << std::endl;
        return;
    }

    // 设置套接字选项
    int opt = 1;
#ifdef WINDOWS
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));
#else
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
#endif

    // 绑定地址
    sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port_);

    if (bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
#ifdef WINDOWS
        int error_code = WSAGetLastError();
        std::cerr << "Bind failed with error code: " << error_code << std::endl;
#else
        std::cerr << "Bind failed" << std::endl;
#endif
#ifdef WINDOWS
        closesocket(server_socket);
#else
        close(server_socket);
#endif
        return;
    }

    // 监听连接
    if (listen(server_socket, 10) == SOCKET_ERROR) {
        std::cerr << "Listen failed" << std::endl;
#ifdef WINDOWS
        closesocket(server_socket);
#else
        close(server_socket);
#endif
        return;
    }

    std::cout << "HTTP Server started on port " << port_ << std::endl;
    std::cout << "Access via: http://localhost:" << port_ << "/cmd?cmd=SET key value" << std::endl;

    // 接受连接
    while (running_) {
        sockaddr_in client_addr;
        int addr_len = sizeof(client_addr);

        // 设置非阻塞以允许优雅退出
#ifdef WINDOWS
        u_long mode = 1;
        ioctlsocket(server_socket, FIONBIO, &mode);
#else
        int flags = fcntl(server_socket, F_GETFL, 0);
        fcntl(server_socket, F_SETFL, flags | O_NONBLOCK);
#endif

        SOCKET client_socket = accept(server_socket, (struct sockaddr*)&client_addr, (socklen_t*)&addr_len);

        if (client_socket != INVALID_SOCKET) {
            // 处理连接
            handleConnection(client_socket);
        } else {
            // 短暂休眠避免 CPU 占用过高
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }

    // 关闭服务器套接字
#ifdef WINDOWS
    closesocket(server_socket);
#else
    close(server_socket);
#endif
}

void HttpServer::handleConnection(int client_socket) {
    char buffer[4096] = {0};
    int bytes_read = recv(client_socket, buffer, sizeof(buffer) - 1, 0);

    if (bytes_read > 0) {
        std::string request(buffer, bytes_read);
        std::string response = parseHttpRequest(request);

        // 发送响应
        send(client_socket, response.c_str(), response.size(), 0);
    }

    // 关闭客户端套接字
#ifdef WINDOWS
    closesocket(client_socket);
#else
    close(client_socket);
#endif
}

std::string HttpServer::parseHttpRequest(const std::string& request) {
    // 查找请求行
    size_t line_end = request.find("\r\n");
    if (line_end == std::string::npos) {
        return "HTTP/1.1 400 Bad Request\r\nContent-Length: 0\r\n\r\n";
    }

    std::string request_line = request.substr(0, line_end);
    
    // 解析 GET 请求
    size_t get_pos = request_line.find("GET ");
    if (get_pos == std::string::npos) {
        return "HTTP/1.1 405 Method Not Allowed\r\nContent-Length: 0\r\n\r\n";
    }

    // 提取路径和查询字符串
    size_t path_start = get_pos + 4;
    size_t path_end = request_line.find(" ", path_start);
    if (path_end == std::string::npos) {
        return "HTTP/1.1 400 Bad Request\r\nContent-Length: 0\r\n\r\n";
    }

    std::string path = request_line.substr(path_start, path_end - path_start);
    
    // 检查是否是 /cmd 路径
    if (path.find("/cmd") != 0) {
        return "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\n\r\n";
    }

    // 提取查询字符串
    size_t query_start = path.find("?");
    std::string query_string = (query_start != std::string::npos) ? 
                               path.substr(query_start + 1) : "";

    // 执行命令
    std::string result = cmd_.executeHttpCommand(query_string);
    
    // 构建 AOF 命令（从查询字符串中提取 cmd 参数）
    size_t cmd_pos = query_string.find("cmd=");
    if (cmd_pos != std::string::npos) {
        std::string cmd_value = query_string.substr(cmd_pos + 4);
        size_t amp_pos = cmd_value.find('&');
        if (amp_pos != std::string::npos) {
            cmd_value = cmd_value.substr(0, amp_pos);
        }
        
        // URL 解码并写入 AOF
        std::string decoded_cmd = cmd_.urlDecode(cmd_value);
        aof_.appendCommand(decoded_cmd + "\n");
    }

    // 构建 HTTP 响应
    std::string response = "HTTP/1.1 200 OK\r\n";
    response += "Content-Type: text/plain\r\n";
    response += "Content-Length: " + std::to_string(result.size()) + "\r\n";
    response += "\r\n";
    response += result;

    return response;
}
