cmake_minimum_required(VERSION 3.10)
project(IntegerCompressionLibrary CXX)

# 设置C++标准为C++14
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 设置编译选项
if(MSVC)
    # Visual Studio编译选项
    add_compile_options(/W4 /WX)
else()
    # GCC/Clang编译选项
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
    # 优化选项
    add_compile_options(-O2)
endif()

# 查找所有源文件
set(SOURCES
    IntegerCodec.cpp
    main.cpp
)

# 查找所有头文件
set(HEADERS
    IntegerCodec.h
)

# 创建可执行文件
add_executable(IntegerCompressionTest ${SOURCES} ${HEADERS})

# 设置输出目录
set_target_properties(IntegerCompressionTest PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

# 启用并行编译（可选）
if(MSVC)
    target_compile_options(IntegerCompressionTest PRIVATE /MP)
endif()