#ifndef INTEGERCODEC_H
#define INTEGERCODEC_H

#include <vector>
#include <cstdint>
#include <chrono>
#include <string>

class IntegerCodec {
public:
    // 构造函数和析构函数
    IntegerCodec();
    ~IntegerCodec();

    // Google Varint (LEB128) 编码/解码
    std::vector<uint8_t> encodeVarint(const std::vector<int32_t>& data);
    std::vector<int32_t> decodeVarint(const std::vector<uint8_t>& encoded);

    // Group Varint (4个一组) 编码/解码
    std::vector<uint8_t> encodeGroupVarint(const std::vector<int32_t>& data);
    std::vector<int32_t> decodeGroupVarint(const std::vector<uint8_t>& encoded);

    // Delta Encoding (差值编码) 编码/解码
    std::vector<uint8_t> encodeDelta(const std::vector<int32_t>& data);
    std::vector<int32_t> decodeDelta(const std::vector<uint8_t>& encoded);

    // ZigZag (有符号转无符号) 编码/解码
    uint32_t encodeZigZag(int32_t value);
    int32_t decodeZigZag(uint32_t value);

    // 组合编码：Delta + ZigZag + Varint
    std::vector<uint8_t> encodeDeltaZigZagVarint(const std::vector<int32_t>& data);
    std::vector<int32_t> decodeDeltaZigZagVarint(const std::vector<uint8_t>& encoded);

    // 压缩率统计
    double calculateCompressionRatio(const std::vector<int32_t>& original, const std::vector<uint8_t>& encoded);

    // 性能测试辅助函数
    template<typename EncodeFunc, typename DecodeFunc>
    void benchmark(const std::vector<int32_t>& data, EncodeFunc encodeFunc, DecodeFunc decodeFunc, const std::string& name);

private:
    // 辅助函数：计算一个整数需要多少字节来编码
    int getVarintSize(uint32_t value);
    
    // 确保数据按4字节对齐
    void alignTo4Bytes(std::vector<int32_t>& data);
};

#endif // INTEGERCODEC_H