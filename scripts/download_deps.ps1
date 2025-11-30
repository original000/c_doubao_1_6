# 下载第三方依赖库

Write-Host "开始下载依赖库..."

# 创建依赖目录
New-Item -ItemType Directory -Force -Path "../deps"

# 下载 cpp-httplib
Write-Host "下载 cpp-httplib..."
Invoke-WebRequest -Uri "https://raw.githubusercontent.com/yhirose/cpp-httplib/master/httplib.h" -OutFile "../deps/httplib.h"

# 下载 nlohmann/json
Write-Host "下载 nlohmann/json..."
Invoke-WebRequest -Uri "https://raw.githubusercontent.com/nlohmann/json/master/single_include/nlohmann/json.hpp" -OutFile "../deps/json.hpp"

# SQLite3将使用系统库或在CMake中配置
Write-Host "SQLite3将使用系统库或在CMake中配置..."

Write-Host "依赖库下载完成！"
