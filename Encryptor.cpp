#include "Encryptor.h"
#include <fstream>
#include <iostream>

// 单个字符加密辅助函数
char encryptChar(char c, int shift, char keyChar) {
    // 处理字母字符的Caesar移位
    if (isalpha(c)) {
        char base = islower(c) ? 'a' : 'A';
        c = base + ((c - base + shift) % 26);
        // 确保处理负数情况
        if (c < base) c += 26;
    }
    // 对所有字符进行XOR加密
    return c ^ keyChar;
}

// 单个字符解密辅助函数
char decryptChar(char c, int shift, char keyChar) {
    // 先进行XOR解密
    c = c ^ keyChar;
    // 处理字母字符的Caesar逆移位
    if (isalpha(c)) {
        char base = islower(c) ? 'a' : 'A';
        c = base + ((c - base - shift) % 26);
        // 确保处理负数情况
        if (c < base) c += 26;
    }
    return c;
}

// 加密字符串
std::string encrypt(const std::string& text, int shift, const std::string& key) {
    std::string result;
    result.reserve(text.length());
    
    for (size_t i = 0; i < text.length(); ++i) {
        char keyChar = key.empty() ? 's' : key[i % key.length()];
        result.push_back(encryptChar(text[i], shift, keyChar));
    }
    
    return result;
}

// 解密字符串
std::string decrypt(const std::string& encrypted, int shift, const std::string& key) {
    std::string result;
    result.reserve(encrypted.length());
    
    for (size_t i = 0; i < encrypted.length(); ++i) {
        char keyChar = key.empty() ? 's' : key[i % key.length()];
        result.push_back(decryptChar(encrypted[i], shift, keyChar));
    }
    
    return result;
}

// 加密文件
bool encryptFile(const std::string& inputFile, const std::string& outputFile, int shift, const std::string& key) {
    std::ifstream inFile(inputFile, std::ios::binary);
    if (!inFile) {
        std::cerr << "Error: Could not open input file '" << inputFile << "'" << std::endl;
        return false;
    }
    
    std::ofstream outFile(outputFile, std::ios::binary);
    if (!outFile) {
        std::cerr << "Error: Could not open output file '" << outputFile << "'" << std::endl;
        inFile.close();
        return false;
    }
    
    char c;
    size_t charCount = 0;
    size_t keyIndex = 0;
    
    while (inFile.get(c)) {
        char keyChar = key.empty() ? 's' : key[keyIndex % key.length()];
        c = encryptChar(c, shift, keyChar);
        outFile.put(c);
        ++charCount;
        ++keyIndex;
    }
    
    inFile.close();
    outFile.close();
    
    std::cout << "Encryption complete: " << charCount << " chars processed" << std::endl;
    return true;
}

// 解密文件
bool decryptFile(const std::string& inputFile, const std::string& outputFile, int shift, const std::string& key) {
    std::ifstream inFile(inputFile, std::ios::binary);
    if (!inFile) {
        std::cerr << "Error: Could not open input file '" << inputFile << "'" << std::endl;
        return false;
    }
    
    std::ofstream outFile(outputFile, std::ios::binary);
    if (!outFile) {
        std::cerr << "Error: Could not open output file '" << outputFile << "'" << std::endl;
        inFile.close();
        return false;
    }
    
    char c;
    size_t charCount = 0;
    size_t keyIndex = 0;
    
    while (inFile.get(c)) {
        char keyChar = key.empty() ? 's' : key[keyIndex % key.length()];
        c = decryptChar(c, shift, keyChar);
        outFile.put(c);
        ++charCount;
        ++keyIndex;
    }
    
    inFile.close();
    outFile.close();
    
    std::cout << "Decryption complete: " << charCount << " chars processed" << std::endl;
    return true;
}