cmake_minimum_required(VERSION 3.10)
project(threadpool CXX)

# 设置C++14标准
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 设置编译选项
if(MSVC)
    add_compile_options(/W4 /WX)
else()
    add_compile_options(-Wall -Wextra -Werror -pedantic)
endif()

# 查找线程库
find_package(Threads REQUIRED)

# 创建可执行文件
add_executable(threadpool 
    main.cpp
    ThreadPool.cpp
    ThreadPool.h
    LockFreeQueue.h
)

# 链接线程库
target_link_libraries(threadpool PRIVATE Threads::Threads)

# 设置输出目录
set_target_properties(threadpool PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

# 显示编译信息
message(STATUS "使用C++标准: ${CMAKE_CXX_STANDARD}")
message(STATUS "编译器: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "线程库: ${CMAKE_THREAD_LIBS_INIT}")