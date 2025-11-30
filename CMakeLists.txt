cmake_minimum_required(VERSION 3.5)
project(VectorDB)

# 设置C++标准为C++14
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 添加编译优化选项
if(MSVC)
    # Visual Studio编译器选项
    add_compile_options(/O2 /EHsc /W3)
else()
    # GCC/Clang编译器选项
    add_compile_options(-O3 -Wall -Wextra -Wpedantic -march=native -ffast-math)
endif()

# 查找所有源文件
file(GLOB SOURCES "*.cpp")

# 创建可执行文件
add_executable(vectordb_main ${SOURCES})

# 链接数学库（对于cos、sin等函数）
target_link_libraries(vectordb_main PRIVATE m)

# 设置输出目录
set(EXECUTABLE_OUTPUT_PATH ${CMAKE_BINARY_DIR}/bin)

# 打印构建信息
message(STATUS "构建系统已配置")
message(STATUS "C++标准: C++14")
message(STATUS "编译器: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
