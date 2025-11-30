# 短链接服务启动和测试指南

## 环境要求

在尝试构建和运行此服务前，请确保您的环境满足以下要求：

- C++17 兼容的编译器（GCC 7+, Clang 5+, MSVC 2019+）
- CMake 3.14+
- SQLite3 开发库

## 构建方法

### 在 Linux/macOS 上构建

```bash
mkdir -p build
cd build
cmake ..
make -j8

# 运行服务
./shortener
```

### 在 Windows 上构建（使用 Visual Studio）

```powershell
mkdir -p build
cd build
cmake .. -G "Visual Studio 17 2022" -A x64
cmake --build . --config Release

# 运行服务
Release\shortener.exe
```

## API 测试方法

服务启动后将在 http://0.0.0.0:8080 运行。您可以使用以下方法测试 API：

### 1. 创建短链接

```bash
# 使用 curl 测试
curl -X POST http://localhost:8080/api/v1/shorten \
  -H "Content-Type: application/json" \
  -d '{"long_url": "https://www.example.com/very/long/path/to/something", "expire_seconds": 86400}'

# 或者使用自定义别名
curl -X POST http://localhost:8080/api/v1/shorten \
  -H "Content-Type: application/json" \
  -d '{"long_url": "https://www.example.com", "custom_alias": "test123"}'
```

### 2. 访问短链接（重定向）

在浏览器中访问：
http://localhost:8080/s/{short_code}

或者使用 curl：
```bash
curl -v http://localhost:8080/s/{short_code}
```

### 3. 查看链接统计

```bash
curl http://localhost:8080/api/v1/links/{link_id}/stats
```

### 4. 禁用链接

```bash
curl -X POST http://localhost:8080/api/v1/links/{link_id}/disable
```

## 验证服务是否运行

服务启动后，您可以：

1. 检查控制台输出是否有 `Server running. Press Ctrl+C to stop.` 消息
2. 尝试访问 http://localhost:8080/api/v1/health 查看健康状态
3. 检查日志文件 `shortlink.log` 是否正常生成

## 常见问题解决

### SQLite3 找不到

如果系统找不到 SQLite3 库，可以：

1. 安装 SQLite3 开发包：
   - Ubuntu: `sudo apt install libsqlite3-dev`
   - CentOS: `sudo yum install sqlite-devel`
   - macOS: `brew install sqlite3`

2. 或者修改 CMakeLists.txt 使用内置的 SQLite3

### 端口被占用

可以修改 Config.h 中的默认端口配置，或者在启动时指定环境变量。

## 压力测试

使用 wrk 或 ab 工具进行压力测试：

```bash
# 使用 wrk
export URL="http://localhost:8080/s/{short_code}"
wrk -t12 -c400 -d30s $URL

# 使用 ab
ab -n 10000 -c 100 http://localhost:8080/s/{short_code}
```
