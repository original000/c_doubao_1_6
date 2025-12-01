#include "IntegerCodec.h"
#include <iostream>
#include <algorithm>
#include <numeric>
#include <string>
#include <sstream>

IntegerCodec::IntegerCodec() {
}

IntegerCodec::~IntegerCodec() {
}

// 计算一个整数需要多少字节来编码
int IntegerCodec::getVarintSize(uint32_t value) {
    int size = 0;
    do {
        size++;
        value >>= 7;
    } while (value > 0);
    return size;
}

// Google Varint (LEB128) 编码
std::vector<uint8_t> IntegerCodec::encodeVarint(const std::vector<int32_t>& data) {
    std::vector<uint8_t> result;
    result.reserve(data.size() * 4); // 预分配空间，最坏情况下每个int32需要5字节

    for (int32_t value : data) {
        uint32_t uvalue = static_cast<uint32_t>(value);
        do {
            uint8_t byte = static_cast<uint8_t>(uvalue & 0x7F);
            uvalue >>= 7;
            if (uvalue > 0) {
                byte |= 0x80; // 设置最高位为1，表示还有后续字节
            }
            result.push_back(byte);
        } while (uvalue > 0);
    }

    return result;
}

// Google Varint (LEB128) 解码
std::vector<int32_t> IntegerCodec::decodeVarint(const std::vector<uint8_t>& encoded) {
    std::vector<int32_t> result;
    result.reserve(encoded.size() / 2); // 预估大小

    size_t pos = 0;
    while (pos < encoded.size()) {
        uint32_t value = 0;
        int shift = 0;
        uint8_t byte;

        do {
            if (pos >= encoded.size()) {
                throw std::runtime_error("Invalid varint encoding");
            }
            byte = encoded[pos++];
            value |= static_cast<uint32_t>((byte & 0x7F)) << shift;
            shift += 7;
        } while ((byte & 0x80) != 0);

        result.push_back(static_cast<int32_t>(value));
    }

    return result;
}

// 确保数据按4字节对齐
void IntegerCodec::alignTo4Bytes(std::vector<int32_t>& data) {
    size_t remainder = data.size() % 4;
    if (remainder != 0) {
        // 添加0来对齐到4的倍数
        data.resize(data.size() + (4 - remainder), 0);
    }
}

// Group Varint (4个一组) 编码
std::vector<uint8_t> IntegerCodec::encodeGroupVarint(const std::vector<int32_t>& data) {
    std::vector<uint8_t> result;
    
    // 创建临时副本以避免修改原始数据
    std::vector<int32_t> tempData = data;
    alignTo4Bytes(tempData);
    
    // 预分配空间
    result.reserve(tempData.size() * 4);
    
    size_t groups = tempData.size() / 4;
    for (size_t g = 0; g < groups; ++g) {
        uint8_t control = 0;
        std::vector<uint8_t> groupBytes;
        
        // 计算每个整数的编码长度并设置控制字节
        for (int i = 0; i < 4; ++i) {
            int32_t value = tempData[g * 4 + i];
            uint32_t uvalue = static_cast<uint32_t>(value);
            
            // 计算需要多少字节（0-3，其中0表示1字节，3表示4字节）
            int bytesNeeded = 0;
            if (uvalue > 0xFFFFFF) bytesNeeded = 3;
            else if (uvalue > 0xFFFF) bytesNeeded = 2;
            else if (uvalue > 0xFF) bytesNeeded = 1;
            
            control |= (bytesNeeded << (i * 2));
            
            // 按小端序添加字节
            groupBytes.push_back(static_cast<uint8_t>(uvalue & 0xFF));
            if (bytesNeeded >= 1) groupBytes.push_back(static_cast<uint8_t>((uvalue >> 8) & 0xFF));
            if (bytesNeeded >= 2) groupBytes.push_back(static_cast<uint8_t>((uvalue >> 16) & 0xFF));
            if (bytesNeeded >= 3) groupBytes.push_back(static_cast<uint8_t>((uvalue >> 24) & 0xFF));
        }
        
        // 添加控制字节和组数据
        result.push_back(control);
        result.insert(result.end(), groupBytes.begin(), groupBytes.end());
    }
    
    return result;
}

// Group Varint (4个一组) 解码
std::vector<int32_t> IntegerCodec::decodeGroupVarint(const std::vector<uint8_t>& encoded) {
    std::vector<int32_t> result;
    result.reserve(encoded.size() / 2); // 预估大小
    
    size_t pos = 0;
    while (pos < encoded.size()) {
        if (pos >= encoded.size()) {
            break;
        }
        
        uint8_t control = encoded[pos++];
        
        // 处理4个整数
        for (int i = 0; i < 4; ++i) {
            int bytesNeeded = ((control >> (i * 2)) & 0x03) + 1; // 转换回1-4字节
            
            if (pos + bytesNeeded > encoded.size()) {
                throw std::runtime_error("Invalid group varint encoding");
            }
            
            uint32_t value = 0;
            // 按小端序读取
            for (int b = 0; b < bytesNeeded; ++b) {
                value |= static_cast<uint32_t>(encoded[pos++]) << (b * 8);
            }
            
            result.push_back(static_cast<int32_t>(value));
        }
    }
    
    return result;
}

// Delta Encoding (差值编码) 编码
std::vector<uint8_t> IntegerCodec::encodeDelta(const std::vector<int32_t>& data) {
    if (data.empty()) {
        return std::vector<uint8_t>();
    }
    
    std::vector<int32_t> deltas;
    deltas.reserve(data.size());
    
    // 第一个值保持不变
    deltas.push_back(data[0]);
    
    // 计算差值
    for (size_t i = 1; i < data.size(); ++i) {
        deltas.push_back(data[i] - data[i-1]);
    }
    
    // 对差值进行Varint编码
    return encodeVarint(deltas);
}

// Delta Encoding (差值编码) 解码
std::vector<int32_t> IntegerCodec::decodeDelta(const std::vector<uint8_t>& encoded) {
    if (encoded.empty()) {
        return std::vector<int32_t>();
    }
    
    // 首先解码Varint编码的差值
    std::vector<int32_t> deltas = decodeVarint(encoded);
    std::vector<int32_t> result;
    result.reserve(deltas.size());
    
    // 还原原始值
    if (!deltas.empty()) {
        result.push_back(deltas[0]);
        for (size_t i = 1; i < deltas.size(); ++i) {
            result.push_back(result.back() + deltas[i]);
        }
    }
    
    return result;
}

// ZigZag (有符号转无符号) 编码
uint32_t IntegerCodec::encodeZigZag(int32_t value) {
    // 正确实现：将负数映射到奇数，正数映射到偶数
    // 对于正数：value * 2
    // 对于负数：-value * 2 - 1
    return (static_cast<uint32_t>(value) << 1) ^ (value >> 31);
}

// ZigZag (有符号转无符号) 解码
int32_t IntegerCodec::decodeZigZag(uint32_t value) {
    // 正确实现：如果是偶数则为正，奇数则为负
    // 对于偶数：value / 2
    // 对于奇数：-((value + 1) / 2)
    return static_cast<int32_t>((value >> 1) ^ -(value & 1));
}

// 组合编码：Delta + ZigZag + Varint
std::vector<uint8_t> IntegerCodec::encodeDeltaZigZagVarint(const std::vector<int32_t>& data) {
    if (data.empty()) {
        return std::vector<uint8_t>();
    }
    
    // 创建临时向量存储ZigZag编码后的uint32值
    std::vector<uint32_t> temp;
    temp.reserve(data.size());
    
    // 第一个值直接应用ZigZag编码
    temp.push_back(encodeZigZag(data[0]));
    
    // 对差值应用Delta编码和ZigZag编码
    for (size_t i = 1; i < data.size(); ++i) {
        int32_t delta = data[i] - data[i-1];
        temp.push_back(encodeZigZag(delta));
    }
    
    // 转换为int32_t进行Varint编码
    std::vector<int32_t> transformed;
    transformed.reserve(temp.size());
    for (uint32_t val : temp) {
        transformed.push_back(static_cast<int32_t>(val));
    }
    
    return encodeVarint(transformed);
}

// 组合编码：Delta + ZigZag + Varint 解码
std::vector<int32_t> IntegerCodec::decodeDeltaZigZagVarint(const std::vector<uint8_t>& encoded) {
    if (encoded.empty()) {
        return std::vector<int32_t>();
    }
    
    // 首先解码Varint编码的数据
    std::vector<int32_t> transformed = decodeVarint(encoded);
    std::vector<int32_t> result;
    result.reserve(transformed.size());
    
    if (!transformed.empty()) {
        // 还原第一个值
        result.push_back(decodeZigZag(static_cast<uint32_t>(transformed[0])));
        
        // 还原其他值
        for (size_t i = 1; i < transformed.size(); ++i) {
            int32_t delta = decodeZigZag(static_cast<uint32_t>(transformed[i]));
            result.push_back(result.back() + delta);
        }
    }
    
    return result;
}

// 计算压缩率
double IntegerCodec::calculateCompressionRatio(const std::vector<int32_t>& original, const std::vector<uint8_t>& encoded) {
    double originalSize = original.size() * sizeof(int32_t);
    double encodedSize = encoded.size() * sizeof(uint8_t);
    return originalSize / encodedSize;
}

// 性能测试辅助函数
 template<typename EncodeFunc, typename DecodeFunc>
 void IntegerCodec::benchmark(const std::vector<int32_t>& data, EncodeFunc encodeFunc, DecodeFunc decodeFunc, const std::string& name) {
    // 测试编码性能
    auto startEncode = std::chrono::high_resolution_clock::now();
    std::vector<uint8_t> encoded = (this->*encodeFunc)(data);
    auto endEncode = std::chrono::high_resolution_clock::now();
    
    // 测试解码性能
    auto startDecode = std::chrono::high_resolution_clock::now();
    std::vector<int32_t> decoded = (this->*decodeFunc)(encoded);
    auto endDecode = std::chrono::high_resolution_clock::now();
    
    // 计算时间
    auto encodeTime = std::chrono::duration_cast<std::chrono::microseconds>(endEncode - startEncode).count();
    auto decodeTime = std::chrono::duration_cast<std::chrono::microseconds>(endDecode - startDecode).count();
    
    // 计算压缩率
    double ratio = calculateCompressionRatio(data, encoded);
    
    // 验证数据正确性
    bool correct = (data.size() == decoded.size());
    if (correct) {
        for (size_t i = 0; i < data.size() && i < decoded.size(); ++i) {
            if (data[i] != decoded[i]) {
                correct = false;
                break;
            }
        }
    }
    
    // 输出结果
    std::cout << name << " 测试结果：" << std::endl;
    std::cout << "  - 压缩率: " << ratio << "x" << std::endl;
    std::cout << "  - 编码时间: " << encodeTime << " μs" << std::endl;
    std::cout << "  - 解码时间: " << decodeTime << " μs" << std::endl;
    std::cout << "  - 数据正确性: " << (correct ? "正确" : "错误") << std::endl;
    std::cout << std::endl;
}

// 显式实例化模板函数
template void IntegerCodec::benchmark(
    const std::vector<int32_t>&, 
    std::vector<uint8_t>(IntegerCodec::*)(const std::vector<int32_t>&), 
    std::vector<int32_t>(IntegerCodec::*)(const std::vector<uint8_t>&), 
    const std::string&);