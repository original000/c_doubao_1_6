# 显示原始文件内容
Write-Host "原始测试文件内容："
Get-Content test.txt
Write-Host ""

# 创建加密输入文件
@"
e
test.txt
encrypted.txt
3
mykey
"@ | Out-File -FilePath input_encrypt.txt -Encoding ascii -NoNewline

Write-Host "开始加密..."
Start-Process -FilePath .\encryptor.exe -RedirectStandardInput .\input_encrypt.txt -Wait -NoNewWindow
Write-Host ""

Write-Host "加密完成，开始解密..."
# 创建解密输入文件
@"
d
encrypted.txt
decrypted.txt
3
mykey
"@ | Out-File -FilePath input_decrypt.txt -Encoding ascii -NoNewline

Start-Process -FilePath .\encryptor.exe -RedirectStandardInput .\input_decrypt.txt -Wait -NoNewWindow
Write-Host ""

# 检查文件是否存在
if (Test-Path decrypted.txt) {
    Write-Host "解密后的文件内容："
    Get-Content decrypted.txt -Raw
    Write-Host ""
    
    # 比较文件
    $original = Get-Content test.txt -Raw
    $decrypted = Get-Content decrypted.txt -Raw
    
    if ($original -eq $decrypted) {
        Write-Host "✅ 测试成功！解密后的文件与原始文件完全一致。"
    } else {
        Write-Host "❌ 测试失败！解密后的文件与原始文件不一致。"
    }
} else {
    Write-Host "❌ 解密文件未生成，请检查程序是否正常运行。"
}

# 清理
Remove-Item input_encrypt.txt, input_decrypt.txt -Force -ErrorAction SilentlyContinue