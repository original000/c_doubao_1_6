cmake_minimum_required(VERSION 3.10)
project(ZeroCopyParser)

# 设置C++标准为C++14
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 添加源文件
set(SOURCES
    main.cpp
)

# 添加头文件目录
include_directories(${CMAKE_CURRENT_SOURCE_DIR})

# 创建可执行文件
add_executable(parser ${SOURCES})

# 编译选项优化
if(MSVC)
    target_compile_options(parser PRIVATE /O2 /Wall)
else()
    target_compile_options(parser PRIVATE -O3 -Wall -Wextra)
endif()

# 运行测试
add_custom_target(run
    COMMAND parser
    DEPENDS parser
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)