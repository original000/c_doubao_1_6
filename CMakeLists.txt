cmake_minimum_required(VERSION 3.10)

# 设置项目名称
project(ConfigCenter)

# 设置C++标准
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 添加源文件
set(SOURCES
    main.cpp
    ConfigManager.cpp
)

# 添加头文件目录
include_directories(${CMAKE_CURRENT_SOURCE_DIR})

# 创建可执行文件
add_executable(config_center ${SOURCES})

# 设置编译选项
if(MSVC)
    # Visual Studio编译器选项
    target_compile_options(config_center PRIVATE /W4 /WX)
else()
    # GCC或Clang编译器选项
    target_compile_options(config_center PRIVATE -Wall -Wextra -pedantic -Werror)
endif()

# 复制配置文件到输出目录
add_custom_command(
    TARGET config_center POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    ${CMAKE_SOURCE_DIR}/default.json
    ${CMAKE_SOURCE_DIR}/dev.json
    $<TARGET_FILE_DIR:config_center>
)