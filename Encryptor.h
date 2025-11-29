#ifndef ENCRYPTOR_H
#define ENCRYPTOR_H

#include <string>

// 加密单个字符字符串
std::string encrypt(const std::string& text, int shift, const std::string& key);

// 解密单个字符字符串
std::string decrypt(const std::string& encrypted, int shift, const std::string& key);

// 加密文件
bool encryptFile(const std::string& inputFile, const std::string& outputFile, int shift, const std::string& key);

// 解密文件
bool decryptFile(const std::string& inputFile, const std::string& outputFile, int shift, const std::string& key);

#endif // ENCRYPTOR_H