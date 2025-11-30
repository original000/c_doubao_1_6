cmake_minimum_required(VERSION 3.10)

# 设置项目名称
project(CoroutineSchedulerDemo CXX)

# 设置 C++14 标准
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 添加源文件
file(GLOB SOURCES "*.cpp")

# 创建可执行文件
add_executable(CoroutineSchedulerDemo ${SOURCES})

# 定义编译选项
if(MSVC)
    target_compile_options(CoroutineSchedulerDemo PRIVATE /W4 /WX)
else()
    target_compile_options(CoroutineSchedulerDemo PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

# 链接 Windows 库（Windows Fiber API）
target_link_libraries(CoroutineSchedulerDemo PRIVATE kernel32)

# 为了方便运行，设置工作目录
set_property(TARGET CoroutineSchedulerDemo PROPERTY VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_BINARY_DIR}")

# 安装规则
install(TARGETS CoroutineSchedulerDemo RUNTIME DESTINATION bin)

# 打印配置信息
message(STATUS "CMake configuration completed for CoroutineSchedulerDemo")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Compiler: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "Build Type: ${CMAKE_BUILD_TYPE}")