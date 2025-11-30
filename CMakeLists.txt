cmake_minimum_required(VERSION 3.14)
project(shortlink_service VERSION 1.0.0)

# C++17 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 设置构建类型
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# 编译选项
if(MSVC)
    add_compile_options(/W4 /WX)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

# 包含目录
include_directories(${CMAKE_SOURCE_DIR})

# 包含目录
include_directories(${CMAKE_SOURCE_DIR}/deps)

# 使用本地SQLite3（如果找不到系统库）
find_package(SQLite3 QUIET)
if(SQLite3_FOUND)
    include_directories(${SQLite3_INCLUDE_DIRS})
else()
    message(WARNING "SQLite3 not found, using local version")
endif()

# 收集源代码
file(GLOB_RECURSE SOURCES
    "src/server/*.cpp"
    "src/service/*.cpp"
    "src/storage/*.cpp"
    "src/utils/*.cpp"
    "main.cpp"
)

# 创建可执行文件
add_executable(shortener ${SOURCES})

# 链接库
target_link_libraries(shortener PRIVATE
    ${SQLite3_LIBRARIES}
)

# 平台特定设置
if(WIN32)
    target_link_libraries(shortener PRIVATE ws2_32)
endif()

# 安装配置
install(TARGETS shortener DESTINATION bin)

# 打印信息
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ compiler: ${CMAKE_CXX_COMPILER}")
message(STATUS "SQLite3: ${SQLite3_VERSION}")
