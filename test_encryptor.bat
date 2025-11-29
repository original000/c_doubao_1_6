@echo off

rem 显示测试文件内容
echo 原始测试文件内容：
type test.txt
echo.

rem 执行加密操作
echo 开始加密...
echo e> input.txt
echo test.txt>> input.txt
echo encrypted.txt>> input.txt
echo 3>> input.txt
echo mykey>> input.txt
encryptor.exe < input.txt
echo.

rem 显示加密后的文件内容（二进制文件可能显示乱码，这是正常的）
echo 加密后的文件内容（可能显示乱码）：
type encrypted.txt
echo.

rem 执行解密操作
echo 开始解密...
echo d> input.txt
echo encrypted.txt>> input.txt
echo decrypted.txt>> input.txt
echo 3>> input.txt
echo mykey>> input.txt
encryptor.exe < input.txt
echo.

rem 显示解密后的文件内容
echo 解密后的文件内容：
type decrypted.txt
echo.

rem 比较原始文件和解密后的文件
echo 比较原始文件和解密后的文件：
fc /b test.txt decrypted.txt
if %errorlevel% equ 0 (
    echo 测试成功！解密后的文件与原始文件完全一致。
) else (
    echo 测试失败！解密后的文件与原始文件不一致。
)

rem 清理临时文件
del input.txt
echo.