cmake_minimum_required(VERSION 3.10)
project(RingBufferTest)

# 设置C++标准为C++14
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 添加编译选项
if(MSVC)
    add_compile_options(/W4 /WX)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

# 查找线程库
find_package(Threads REQUIRED)

# 添加可执行文件
add_executable(ring_buffer_test
    main.cpp
    RingBuffer.cpp
)

# 链接线程库
target_link_libraries(ring_buffer_test PRIVATE Threads::Threads)

# 设置输出目录
set_target_properties(ring_buffer_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

# 安装目标（可选）
install(TARGETS ring_buffer_test
    RUNTIME DESTINATION bin
)
