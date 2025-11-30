# 高性能短链接服务

一个使用 C++17 实现的高性能短链接服务后端，支持 5000+ QPS。

## 功能特性

- 生成短链接（支持自定义别名和过期时间）
- 302 重定向（支持访问统计）
- 链接访问统计查询
- 链接禁用功能
- LRU 缓存优化性能
- 线程池并发处理
- 异步日志记录
- SQLite 数据库存储

## 技术栈

- C++17 + CMake
- cpp-httplib（HTTP 服务器）
- SQLite3（数据库）
- nlohmann/json（JSON 解析）
- 自定义线程池（16线程）
- LRU 缓存（容量 10000）

## 接口说明

### 创建短链接
- **URL**: POST `/api/v1/shorten`
- **请求体**:
  ```json
  {
    "long_url": "https://example.com/very/long/url",
    "custom_alias": "optional-alias",  // 可选
    "expire_seconds": 86400  // 可选，0 表示永不过期
  }
  ```

### 短链接重定向
- **URL**: GET `/s/{code}`
- **返回**: 302 重定向到原始 URL

### 获取链接统计
- **URL**: GET `/api/v1/links/{id}/stats`
- **返回**: 链接详情和最近 20 次访问记录

### 禁用链接
- **URL**: POST `/api/v1/links/{id}/disable`
- **返回**: 禁用结果

## 编译运行

### 编译

```bash
mkdir build
cd build
cmake ..
make
```

### 运行

```bash
./shortener
```

服务将在 http://0.0.0.0:8080 启动。

## 项目结构

```
├── CMakeLists.txt      # CMake 构建配置
├── main.cpp            # 主入口文件
├── src/
│   ├── server/         # HTTP 服务器相关
│   │   ├── HttpServer.h
│   │   └── HttpServer.cpp
│   ├── service/        # 业务逻辑层
│   │   ├── ShortenService.h
│   │   └── ShortenService.cpp
│   ├── storage/        # 数据存储层
│   │   ├── SqliteStorage.h
│   │   └── SqliteStorage.cpp
│   ├── cache/          # 缓存层
│   │   └── LRUCache.h
│   ├── model/          # 数据模型
│   │   ├── ShortLink.h
│   │   └── Stats.h
│   └── utils/          # 工具类
│       ├── Logger.h
│       ├── Logger.cpp
│       ├── Config.h
│       └── Config.cpp
├── .gitignore
└── README.md
```
