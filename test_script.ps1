Write-Host "原始测试文件内容："
Get-Content test.txt
Write-Host ""

# 创建加密输入文件
@' 
e
test.txt
encrypted.txt
3
mykey
'@ | Out-File -FilePath input_encrypt.txt -Encoding ascii

Write-Host "开始加密..."
Start-Process -FilePath .\encryptor.exe -RedirectStandardInput .\input_encrypt.txt -Wait
Write-Host ""

Write-Host "加密完成，开始解密..."
# 创建解密输入文件
@' 
d
encrypted.txt
decrypted.txt
3
mykey
'@ | Out-File -FilePath input_decrypt.txt -Encoding ascii

Start-Process -FilePath .\encryptor.exe -RedirectStandardInput .\input_decrypt.txt -Wait
Write-Host ""

Write-Host "解密后的文件内容："
Get-Content decrypted.txt -Raw
Write-Host ""

Write-Host "比较原始文件和解密后的文件："
 = Get-Content test.txt -Raw
 = Get-Content decrypted.txt -Raw

if ( -eq ) {
    Write-Host "测试成功！解密后的文件与原始文件完全一致。"
} else {
    Write-Host "测试失败！解密后的文件与原始文件不一致。"
}

# 清理临时文件
Remove-Item input_encrypt.txt, input_decrypt.txt -Force -ErrorAction SilentlyContinue
