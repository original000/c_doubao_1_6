#include "Encryptor.h"
#include <iostream>
#include <string>

int main() {
    std::string mode;
    std::string inputFile;
    std::string outputFile;
    int shift;
    std::string key;
    
    // 获取模式选择
    std::cout << "Enter mode (e for encrypt, d for decrypt): ";
    std::getline(std::cin, mode);
    
    // 验证模式
    if (mode != "e" && mode != "d") {
        std::cerr << "Error: Invalid mode. Please enter 'e' for encrypt or 'd' for decrypt." << std::endl;
        return 1;
    }
    
    // 获取输入文件路径
    std::cout << "Enter input file path: ";
    std::getline(std::cin, inputFile);
    
    // 获取输出文件路径
    std::cout << "Enter output file path: ";
    std::getline(std::cin, outputFile);
    
    // 获取移位数
    std::cout << "Enter shift value (1-25): ";
    std::string shiftStr;
    std::getline(std::cin, shiftStr);
    
    try {
        shift = std::stoi(shiftStr);
        // 验证移位数范围
        if (shift < 1 || shift > 25) {
            std::cerr << "Error: Shift value must be between 1 and 25." << std::endl;
            return 1;
        }
    } catch (const std::invalid_argument&) {
        std::cerr << "Error: Invalid shift value. Please enter a number." << std::endl;
        return 1;
    } catch (const std::out_of_range&) {
        std::cerr << "Error: Shift value out of range." << std::endl;
        return 1;
    }
    
    // 获取密钥
    std::cout << "Enter key (default 'secret' if empty): ";
    std::getline(std::cin, key);
    
    // 如果密钥为空，使用默认密钥"secret"
    if (key.empty()) {
        key = "secret";
    }
    
    // 执行加密或解密
    bool success = false;
    if (mode == "e") {
        success = encryptFile(inputFile, outputFile, shift, key);
    } else { // mode == "d"
        success = decryptFile(inputFile, outputFile, shift, key);
    }
    
    if (!success) {
        std::cerr << "Operation failed." << std::endl;
        return 1;
    }
    
    return 0;
}