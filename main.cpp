#include "Parser.h"
#include "Combinators.h"
#include <iostream>
#include <chrono>
#include <sstream>
#include <map>
#ifdef _WIN32
#include <windows.h>
#endif

// 辅助函数：打印解析结果 - 默认模板
template<typename T>
void print_result(const Parser::Result<T>& result, const std::string& prefix = "") {
    if (result.value.has_value()) {
        std::cout << prefix << "解析成功: <类型>" << std::endl;
        if (!result.remaining.empty()) {
            std::cout << prefix << "剩余内容: \"" << std::string(result.remaining.data(), result.remaining.size()) << "\"" << std::endl;
        }
    } else {
        std::cout << prefix << "解析失败" << std::endl;
    }
}

// StringView特化
template<>
void print_result<StringView>(const Parser::Result<StringView>& result, const std::string& prefix) {
    if (result.value.has_value()) {
        std::cout << prefix << "解析成功: \"" 
                  << std::string((*result.value).data(), (*result.value).size()) << "\"" << std::endl;
        if (!result.remaining.empty()) {
            std::cout << prefix << "剩余内容: \"" 
                      << std::string(result.remaining.data(), result.remaining.size()) << "\"" << std::endl;
        }
    } else {
        std::cout << prefix << "解析失败" << std::endl;
    }
}

// char特化
template<>
void print_result<char>(const Parser::Result<char>& result, const std::string& prefix) {
    if (result.value.has_value()) {
        std::cout << prefix << "解析成功: '" << *result.value << "'" << std::endl;
        if (!result.remaining.empty()) {
            std::cout << prefix << "剩余内容: \"" 
                      << std::string(result.remaining.data(), result.remaining.size()) << "\"" << std::endl;
        }
    } else {
        std::cout << prefix << "解析失败" << std::endl;
    }
}

// std::vector<char>特化
template<>
void print_result<std::vector<char>>(const Parser::Result<std::vector<char>>& result, const std::string& prefix) {
    if (result.value.has_value()) {
        std::cout << prefix << "解析成功: [";
        for (size_t i = 0; i < result.value->size(); ++i) {
            if (i > 0) std::cout << ", ";
            std::cout << "'" << (*result.value)[i] << "'";
        }
        std::cout << "]" << std::endl;
        if (!result.remaining.empty()) {
            std::cout << prefix << "剩余内容: \"" 
                      << std::string(result.remaining.data(), result.remaining.size()) << "\"" << std::endl;
        }
    } else {
        std::cout << prefix << "解析失败" << std::endl;
    }
}

// std::vector<StringView>特化
template<>
void print_result<std::vector<StringView>>(const Parser::Result<std::vector<StringView>>& result, const std::string& prefix) {
    if (result.value.has_value()) {
        std::cout << prefix << "解析成功: [";
        for (size_t i = 0; i < result.value->size(); ++i) {
            if (i > 0) std::cout << ", ";
            std::cout << "\"" 
                      << std::string((*result.value)[i].data(), (*result.value)[i].size()) << "\"";
        }
        std::cout << "]" << std::endl;
        if (!result.remaining.empty()) {
            std::cout << prefix << "剩余内容: \"" 
                      << std::string(result.remaining.data(), result.remaining.size()) << "\"" << std::endl;
        }
    } else {
        std::cout << prefix << "解析失败" << std::endl;
    }
}

// std::tuple<StringView, StringView>特化
template<>
void print_result<std::tuple<StringView, StringView>>(const Parser::Result<std::tuple<StringView, StringView>>& result, const std::string& prefix) {
    if (result.value.has_value()) {
        std::cout << prefix << "解析成功: (\"" 
                  << std::string(std::get<0>(*result.value).data(), std::get<0>(*result.value).size()) 
                  << ", \"" 
                  << std::string(std::get<1>(*result.value).data(), std::get<1>(*result.value).size()) 
                  << ")" << std::endl;
        if (!result.remaining.empty()) {
            std::cout << prefix << "剩余内容: \"" 
                      << std::string(result.remaining.data(), result.remaining.size()) << "\"" << std::endl;
        }
    } else {
        std::cout << prefix << "解析失败" << std::endl;
    }
}

// uint32_t特化
template<>
void print_result<uint32_t>(const Parser::Result<uint32_t>& result, const std::string& prefix) {
    if (result.value.has_value()) {
        std::cout << prefix << "解析成功: " << *result.value << std::endl;
        if (!result.remaining.empty()) {
            std::cout << prefix << "剩余内容: \"" 
                      << std::string(result.remaining.data(), result.remaining.size()) << "\"" << std::endl;
        }
    } else {
        std::cout << prefix << "解析失败" << std::endl;
    }
}

// uint16_t特化
template<>
void print_result<uint16_t>(const Parser::Result<uint16_t>& result, const std::string& prefix) {
    if (result.value.has_value()) {
        std::cout << prefix << "解析成功: " << *result.value << std::endl;
        if (!result.remaining.empty()) {
            std::cout << prefix << "剩余内容: \"" 
                      << std::string(result.remaining.data(), result.remaining.size()) << "\"" << std::endl;
        }
    } else {
        std::cout << prefix << "解析失败" << std::endl;
    }
}

// std::tuple<StringView, int, StringView>特化
template<>
void print_result<std::tuple<StringView, int, StringView>>(const Parser::Result<std::tuple<StringView, int, StringView>>& result, const std::string& prefix) {
    if (result.value.has_value()) {
        std::cout << prefix << "解析成功: (\"" 
                  << std::string(std::get<0>(*result.value).data(), std::get<0>(*result.value).size()) 
                  << ", " << std::get<1>(*result.value) << ", \""
                  << std::string(std::get<2>(*result.value).data(), std::get<2>(*result.value).size()) 
                  << ")" << std::endl;
        if (!result.remaining.empty()) {
            std::cout << prefix << "剩余内容: \"" 
                      << std::string(result.remaining.data(), result.remaining.size()) << "\"" << std::endl;
        }
    } else {
        std::cout << prefix << "解析失败" << std::endl;
    }
}

// std::tuple<std::tuple<StringView, StringView>>特化（用于seq多个解析器的结果）
template<>
void print_result<std::tuple<std::tuple<StringView, StringView>>>(const Parser::Result<std::tuple<std::tuple<StringView, StringView>>>& result, const std::string& prefix) {
    if (result.value.has_value()) {
        std::cout << prefix << "解析成功: <嵌套元组>" << std::endl;
        if (!result.remaining.empty()) {
            std::cout << prefix << "剩余内容: \"" 
                      << std::string(result.remaining.data(), result.remaining.size()) << "\"" << std::endl;
        }
    } else {
        std::cout << prefix << "解析失败" << std::endl;
    }
}

// 1. Redis RESP批量字符串解析
void test_redis_resp() {
    std::cout << "=== Redis RESP批量字符串解析测试 ===" << std::endl;
    
    // RESP批量字符串格式: $<length>\r\n<data>\r\n
    // 解析长度数字
    auto digit_parser = Parser::digit();
    auto digits_parser = Parser::many1(digit_parser);
    auto length_parser = Parser::map<std::vector<char>, int>(
        digits_parser,
        std::function<int(const std::vector<char>&)>(
            [](const std::vector<char>& digits) {
                int length = 0;
                for (char c : digits) {
                    length = length * 10 + (c - '0');
                }
                return length;
            }
        )
    );
    
    // 解析CRLF
    auto crlf_parser = Parser::tag("\r\n");
    
    // 完整的RESP批量字符串解析器
    auto resp_bulk_string_parser = Parser::seq(
        Parser::tag("$"),
        length_parser,
        crlf_parser
    );
    
    // 使用flat_map来根据长度解析实际数据
    auto complete_resp_parser = Parser::flat_map<std::tuple<StringView, int, StringView>, std::tuple<StringView, StringView>>(
        resp_bulk_string_parser,
        std::function<Parser::ParserFn<std::tuple<StringView, StringView>>(const std::tuple<StringView, int, StringView>&)>(
            [crlf_parser](const std::tuple<StringView, int, StringView>& tuple) {
                int length = std::get<1>(tuple);
                return Parser::seq(
                    Parser::take(length),
                    crlf_parser
                );
            }
        )
    );
    
    // 测试用例
    StringView test_input = "$5\r\nhello\r\n$11\r\nworldhello\r\n";
    std::cout << "输入: \"" << std::string(test_input.data(), test_input.size()) << "\"" << std::endl;
    
    auto result = complete_resp_parser(test_input);
    print_result(result, "1. ");
    
    // 继续解析剩余内容
    if (result.value.has_value() && !result.remaining.empty()) {
        auto result2 = complete_resp_parser(result.remaining);
        print_result(result2, "2. ");
    }
    
    std::cout << std::endl;
}

// 2. HTTP/1.1简单请求头解析
void test_http_header() {
    std::cout << "=== HTTP/1.1简单请求头解析测试 ===" << std::endl;
    
    // HTTP请求行解析
    auto method_parser = Parser::take_until(" ");
    auto path_parser = Parser::preceded(Parser::tag(" "), Parser::take_until(" "));
    auto version_parser = Parser::preceded(Parser::tag(" "), Parser::take_until("\r\n"));
    auto request_line_parser = Parser::seq(method_parser, path_parser, version_parser);
    
    // 头部字段解析
    auto header_name_parser = Parser::take_until(": ");
    auto header_value_parser = Parser::preceded(Parser::tag(": "), Parser::take_until("\r\n"));
    auto header_field_parser = Parser::seq(header_name_parser, header_value_parser);
    auto headers_parser = Parser::many0(header_field_parser);
    
    // 完整的HTTP请求解析器
    auto http_request_parser = Parser::seq(
        request_line_parser,
        Parser::tag("\r\n")
    );
    
    // 测试用例
    StringView test_input = "GET /index.html HTTP/1.1\r\n" 
                                 "Host: example.com\r\n" 
                                 "User-Agent: Test Parser\r\n" 
                                 "Content-Length: 12\r\n" 
                                 "\r\n" 
                                 "Hello World!";
    
    std::cout << "输入: \"" << std::string(test_input.data(), std::min(test_input.size(), size_t(150))) << "...\"" << std::endl;
    
    auto result = http_request_parser(test_input);
    print_result(result, "请求行: ");
    
    // 解析头部字段
    if (result.value.has_value()) {
        StringView remaining = result.remaining;
        std::map<std::string, std::string> headers_map;
        
        while (true) {
            auto header_result = header_field_parser(remaining);
            if (!header_result.value.has_value()) {
                break;
            }
            
            std::string name(std::get<0>(*header_result.value).data(), std::get<0>(*header_result.value).size());
            std::string value(std::get<1>(*header_result.value).data(), std::get<1>(*header_result.value).size());
            headers_map[name] = value;
            remaining = header_result.remaining;
        }
        
        // 输出头部字段
        std::cout << "头部字段: " << std::endl;
        for (const auto& header_pair : headers_map) {
            std::cout << "  " << header_pair.first << ": " << header_pair.second << std::endl;
        }
    }
    
    std::cout << std::endl;
}

// 3. 自定义二进制协议解析
void test_binary_protocol() {
    std::cout << "=== 自定义二进制协议解析测试 ===" << std::endl;
    
    // 自定义二进制协议格式:
    // - 2字节：消息类型（小端）
    // - 2字节：负载长度（小端）
    // - 负载：根据长度可变
    // - 4字节：CRC32校验（小端，这里简化处理）
    
    // 消息类型和负载长度解析
    auto type_parser = Parser::le_u16();
    auto length_parser = Parser::le_u16();
    
    // 头部解析器
    auto header_parser = Parser::seq(type_parser, length_parser);
    
    // 完整的消息解析器
    auto message_parser = Parser::flat_map<std::tuple<uint16_t, uint16_t>, std::tuple<StringView, StringView>>(
        header_parser,
        std::function<Parser::ParserFn<std::tuple<StringView, StringView>>(const std::tuple<uint16_t, uint16_t>&)>(
            [](const std::tuple<uint16_t, uint16_t>& header) {
                uint16_t length = std::get<1>(header);
                
                // 解析负载和CRC（简化处理）
                return Parser::seq(
                    Parser::take(length),
                    Parser::take(4) // CRC32
                );
            }
        )
    );
    
    // 构造二进制测试数据
    // 类型: 0x01, 长度: 0x05, 负载: "hello", CRC: 0x00000000
    std::string binary_data;
    binary_data += static_cast<char>(0x01); // 类型低字节
    binary_data += static_cast<char>(0x00); // 类型高字节
    binary_data += static_cast<char>(0x05); // 长度低字节
    binary_data += static_cast<char>(0x00); // 长度高字节
    binary_data += "hello";                  // 负载
    binary_data += "\x00\x00\x00\x00"; // CRC（简化）
    
    StringView test_input(binary_data);
    std::cout << "二进制数据长度: " << test_input.size() << " 字节" << std::endl;
    
    auto result = message_parser(test_input);
    
    if (result.value.has_value()) {
        StringView payload = std::get<0>(*result.value);
        StringView crc = std::get<1>(*result.value);
        
        std::cout << "解析成功: " << std::endl;
        std::cout << "  负载: \"" << std::string(payload.data(), payload.size()) << "\"" << std::endl;
        std::cout << "  CRC长度: " << crc.size() << " 字节" << std::endl;
    } else {
        std::cout << "解析失败" << std::endl;
    }
    
    std::cout << std::endl;
}

// 4. 压测：take(4) + tag("PING")组合
void benchmark_parser() {
    std::cout << "=== 解析器性能压测 ===" << std::endl;
    
    // 创建测试解析器：先取4个字符，然后匹配"PING"
    auto ping_parser = Parser::seq(
        Parser::take(4),
        Parser::tag("PING")
    );
    
    // 创建测试数据
    std::string test_data = "1234PING";
    StringView input(test_data);
    
    const int iterations = 10000;
    
    // 开始计时
    auto start = std::chrono::high_resolution_clock::now();
    
    int success_count = 0;
    for (int i = 0; i < iterations; ++i) {
        auto result = ping_parser(input);
        if (result.value.has_value()) {
            success_count++;
        }
    }
    
    // 结束计时
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
    
    std::cout << "压测结果：" << std::endl;
    std::cout << "  总迭代次数: " << iterations << std::endl;
    std::cout << "  成功次数: " << success_count << std::endl;
    std::cout << "  总耗时: " << duration << " μs" << std::endl;
    std::cout << "  平均每次耗时: " << (duration / iterations) << " μs" << std::endl;
    std::cout << "  每秒处理: " << (1000000.0 * iterations / duration) << " 次" << std::endl;
    
    std::cout << std::endl;
}

int main() {
#ifdef _WIN32
    // 设置Windows控制台输出为UTF-8编码
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif
    
    std::cout << "零拷贝字节流解析器测试程序" << std::endl;
    std::cout << "==========================" << std::endl;
    std::cout << std::endl;
    
    // 运行各种测试
    test_redis_resp();
    test_http_header();
    test_binary_protocol();
    benchmark_parser();
    
    std::cout << "所有测试完成！" << std::endl;
    return 0;
}