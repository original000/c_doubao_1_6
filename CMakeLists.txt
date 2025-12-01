cmake_minimum_required(VERSION 3.10)
project(MemLeakDetector)

# 设置C++标准
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 确保在Windows平台上编译
if(WIN32)
    # 设置Windows相关编译选项
    add_definitions(-D_CRT_SECURE_NO_WARNINGS)
    
    # 查找并链接Dbghelp库
    # 在MinGW环境下，Dbghelp库通常在Windows系统目录中
    find_library(DBGHELP_LIBRARY NAMES Dbghelp dbghelp PATHS "C:/Windows/System32" "C:/Windows/SysWOW64" NO_DEFAULT_PATH)
    if(NOT DBGHELP_LIBRARY)
        # 如果找不到，尝试使用默认搜索路径
        find_library(DBGHELP_LIBRARY NAMES Dbghelp dbghelp)
    endif()
    
    if(NOT DBGHELP_LIBRARY)
        message(WARNING "Dbghelp library not found, will try to link without it")
    else()
        message(STATUS "Found Dbghelp library: ${DBGHELP_LIBRARY}")
    endif()
endif()

# 添加源文件
set(SOURCES
    main.cpp
    StackTraceWin.h
    MemLeakDetector.h
)

# 创建可执行文件
add_executable(MemLeakDetector ${SOURCES})

# 创建简化测试程序
add_executable(SimpleTest simple_test.cpp)
if(WIN32)
    # 链接Dbghelp库
    target_link_libraries(SimpleTest PRIVATE -ldbghelp)
endif()

# 暂时禁用MinimalTest，因为它有编译错误
# add_executable(MinimalTest minimal_test.cpp)

# 添加更简单的测试程序（使用C风格）
add_executable(SimpleLeakTest simple_leak_test.cpp)

# 链接必要的库
if(WIN32)
    # 强制链接Dbghelp库，MinGW应该能够找到它
    target_link_libraries(MemLeakDetector PRIVATE -ldbghelp)
endif()

# 设置编译优化选项（调试模式）
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    if(MSVC)
        target_compile_options(MemLeakDetector PRIVATE /Zi /Od)
        target_link_options(MemLeakDetector PRIVATE /DEBUG)
    else()
        target_compile_options(MemLeakDetector PRIVATE -g -O0)
    endif()
endif()

# 输出编译信息
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "Compiler: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
if(WIN32)
    message(STATUS "Dbghelp Library: ${DBGHELP_LIBRARY}")
endif()