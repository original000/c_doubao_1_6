cmake_minimum_required(VERSION 3.10)
project(ObjectPoolDemo)

# 设置C++14标准
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 确保使用MinGW编译器
if(MINGW)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -pedantic")
endif()

# 添加源文件
add_executable(ObjectPoolDemo
    ObjectPool.h
    ObjectPool.cpp
    main.cpp
)

# 链接必要的库（如需要线程支持）
target_link_libraries(ObjectPoolDemo PRIVATE pthread)