cmake_minimum_required(VERSION 3.5)
project(AsyncLogger VERSION 1.0.0)

# 设置C++标准
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 设置编译选项
if(MSVC)
    add_compile_options(/W4 /WX)
else()
    add_compile_options(-Wall -Wextra -Werror -g)
endif()

# 查找并添加源文件
file(GLOB SOURCES "*.cpp")

# 创建可执行文件
add_executable(async_logger main.cpp AsyncLogger.cpp LogFile.cpp)

# 在Windows上需要链接ws2_32库
if(WIN32)
    target_link_libraries(async_logger ws2_32)
endif()

# 创建环境检查程序
add_executable(check_env check_env.cpp)

# 输出编译信息
message(STATUS "========================================")
message(STATUS "Project: ${PROJECT_NAME} ${PROJECT_VERSION}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Compiler: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "========================================")

# 添加安装目标 (可选)
install(TARGETS async_logger check_env
        RUNTIME DESTINATION bin)

# 添加测试 (可选)
enable_testing()
add_test(NAME test_logger COMMAND async_logger)

# 添加清理目标 (可选)
add_custom_target(clean-all
    COMMAND ${CMAKE_COMMAND} -E remove_directory ${CMAKE_BINARY_DIR}
    COMMENT "Clean all build files")