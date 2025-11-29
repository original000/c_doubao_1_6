# Display original file content
Write-Host "Original test file content:"
Get-Content test.txt
Write-Host ""

# Create encryption input file
@"
e
test.txt
encrypted.txt
3
mykey
"@ | Out-File -FilePath input_encrypt.txt -Encoding ascii -NoNewline

Write-Host "Starting encryption..."
Start-Process -FilePath .\encryptor.exe -RedirectStandardInput .\input_encrypt.txt -Wait -NoNewWindow
Write-Host ""

Write-Host "Encryption complete, starting decryption..."
# Create decryption input file
@"
d
encrypted.txt
decrypted.txt
3
mykey
"@ | Out-File -FilePath input_decrypt.txt -Encoding ascii -NoNewline

Start-Process -FilePath .\encryptor.exe -RedirectStandardInput .\input_decrypt.txt -Wait -NoNewWindow
Write-Host ""

# Check if decrypted file exists
if (Test-Path decrypted.txt) {
    Write-Host "Decrypted file content:"
    Get-Content decrypted.txt -Raw
    Write-Host ""
    
    # Compare files
    $original = Get-Content test.txt -Raw
    $decrypted = Get-Content decrypted.txt -Raw
    
    if ($original -eq $decrypted) {
        Write-Host "SUCCESS! Decrypted file matches original file."
    } else {
        Write-Host "FAILURE! Decrypted file does not match original file."
    }
} else {
    Write-Host "FAILURE! Decrypted file was not generated."
}

# Clean up
Remove-Item input_encrypt.txt, input_decrypt.txt -Force -ErrorAction SilentlyContinue