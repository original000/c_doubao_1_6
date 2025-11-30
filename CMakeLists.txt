cmake_minimum_required(VERSION 3.10)
project(mini_redis)

# 设置 C++ 标准
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 检测操作系统
message(STATUS "Building on: ${CMAKE_SYSTEM_NAME}")
if(WIN32)
    message(STATUS "Windows platform detected")
    add_definitions(-DWINDOWS)
else()
    message(STATUS "Non-Windows platform detected")
endif()

# 查找线程库
find_package(Threads REQUIRED)

# 添加可执行文件
add_executable(mini_redis
    main.cpp
    src/Database.cpp
    src/Command.cpp
    src/AofPersistence.cpp
    src/HttpServer.cpp
)

# 添加头文件目录
target_include_directories(mini_redis PRIVATE src)

# 链接线程库
target_link_libraries(mini_redis Threads::Threads)

# Windows 平台特殊处理
if(WIN32)
    # Windows 不需要额外链接 pthread
    target_link_libraries(mini_redis wsock32 ws2_32)
else()
    # Linux/Unix 需要链接 pthread
    target_link_libraries(mini_redis pthread)
endif()

# 清理目标
add_custom_target(clean_all
    COMMAND ${CMAKE_COMMAND} -E remove_directory ${CMAKE_BINARY_DIR}
    COMMAND ${CMAKE_COMMAND} -E remove ${CMAKE_SOURCE_DIR}/aof.appendonly
    COMMENT "Clean all build files")
