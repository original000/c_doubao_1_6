#ifndef PARSER_H
#define PARSER_H

#include <string>
#include <functional>
#include <cctype>
#include <cstdint>
#include <cstring>

// 为C++14兼容，实现简单的Optional类
template<typename T>
class Optional {
public:
    Optional() : has_value_(false) {}
    Optional(const T& value) : has_value_(true), value_(value) {}
    Optional(T&& value) : has_value_(true), value_(std::move(value)) {}
    
    bool has_value() const { return has_value_; }
    explicit operator bool() const { return has_value_; }
    
    const T& operator*() const {
        if (!has_value_) throw std::runtime_error("Optional has no value");
        return value_;
    }
    
    T& operator*() {
        if (!has_value_) throw std::runtime_error("Optional has no value");
        return value_;
    }
    
    const T* operator->() const {
        if (!has_value_) throw std::runtime_error("Optional has no value");
        return &value_;
    }
    
    T* operator->() {
        if (!has_value_) throw std::runtime_error("Optional has no value");
        return &value_;
    }
    
private:
    bool has_value_;
    T value_;
};

// 定义std命名空间的别名，方便使用
namespace std {
    template<typename T>
    using optional = Optional<T>;
    
    // 模拟std::nullopt
    struct nullopt_t {};
    constexpr nullopt_t nullopt{};
}

// 为C++14兼容，实现简单的StringView类
class StringView {
public:
    StringView() : data_(nullptr), size_(0) {}
    
    StringView(const char* str) : data_(str), size_(str ? std::strlen(str) : 0) {}
    
    StringView(const char* str, size_t len) : data_(str), size_(len) {}
    
    StringView(const std::string& str) : data_(str.data()), size_(str.size()) {}
    
    char operator[](size_t pos) const { return data_[pos]; }
    
    const char* data() const { return data_; }
    
    size_t size() const { return size_; }
    
    bool empty() const { return size_ == 0; }
    
    StringView substr(size_t pos) const {
        if (pos > size_) pos = size_;
        return StringView(data_ + pos, size_ - pos);
    }
    
    StringView substr(size_t pos, size_t len) const {
        if (pos > size_) pos = size_;
        if (len > size_ - pos) len = size_ - pos;
        return StringView(data_ + pos, len);
    }
    
    size_t find(const StringView& substr) const {
        if (substr.size() > size_) return npos;
        
        for (size_t i = 0; i <= size_ - substr.size(); ++i) {
            bool match = true;
            for (size_t j = 0; j < substr.size(); ++j) {
                if (data_[i + j] != substr[j]) {
                    match = false;
                    break;
                }
            }
            if (match) return i;
        }
        return npos;
    }
    
    bool operator==(const StringView& other) const {
        if (size_ != other.size_) return false;
        for (size_t i = 0; i < size_; ++i) {
            if (data_[i] != other.data_[i]) return false;
        }
        return true;
    }
    
    static constexpr size_t npos = static_cast<size_t>(-1);
    
private:
    const char* data_;
    size_t size_;
};

namespace Parser {

// 解析结果类型模板
template<typename T>
struct Result {
    Optional<T> value;
    StringView remaining;
};

// 解析器类型模板
template<typename T>
using ParserFn = std::function<Result<T>(StringView)>;

// take解析器结构体实现 - StringView特化
struct TakeStringViewParser {
    size_t n;
    
    Result<StringView> operator()(StringView input) {
        if (input.size() >= n) {
            return {input.substr(0, n), input.substr(n)};
        }
        Result<StringView> result;
        result.value = Optional<StringView>();
        result.remaining = input;
        return result;
    }
};

// take解析器结构体实现 - std::string特化
struct TakeStringParser {
    size_t n;
    
    Result<std::string> operator()(StringView input) const {
        size_t n = this->n;
        if (input.size() >= n) {
            // 正确转换StringView到std::string
            Result<std::string> result;
            StringView substr_view = input.substr(0, n);
            std::string str_val(substr_view.data(), substr_view.size());
            result.value = Optional<std::string>(str_val);
            result.remaining = input.substr(n);
            return result;
        }
        Result<std::string> result;
        result.value = Optional<std::string>();
        result.remaining = input;
        return result;
    }
};

template<typename T>
ParserFn<T> take(size_t n) {
    // 基础实现，派生类可以覆盖
    return [n](StringView input) -> Result<T> {
        if (input.size() >= n) {
            // 使用构造函数而不是初始化列表
            Result<T> result;
            result.value = Optional<T>(input.substr(0, n));
            result.remaining = input.substr(n);
            return result;
        }
        Result<T> result;
        result.value = Optional<T>();
        result.remaining = input;
        return result;
    };
}

// 特化版本
template<> ParserFn<StringView> take(size_t n) {
    return TakeStringViewParser{n};
}

template<> ParserFn<std::string> take(size_t n) {
    return TakeStringParser{n};
}

// 简单版本的take函数，只返回StringView类型
ParserFn<StringView> take(size_t n) {
    return TakeStringViewParser{n};
}

// 不支持显式模板参数，简化设计

// 基础解析器：获取直到指定分隔符的内容
ParserFn<StringView> take_until(StringView delimiter) {
    return [delimiter](StringView input) -> Result<StringView> {
        size_t pos = input.find(delimiter);
        if (pos != StringView::npos) {
            return {input.substr(0, pos), input.substr(pos + delimiter.size())};
        }
        Result<StringView> result;
        result.value = Optional<StringView>();
        result.remaining = input;
        return result;
    };
}

// 基础解析器：匹配指定标签
ParserFn<StringView> tag(StringView expected) {
    return [expected](StringView input) -> Result<StringView> {
        if (input.size() >= expected.size() && input.substr(0, expected.size()) == expected) {
            return {expected, input.substr(expected.size())};
        }
        Result<StringView> result;
        result.value = Optional<StringView>();
        result.remaining = input;
        return result;
    };
}

// 基础解析器：匹配单个数字
ParserFn<char> digit() {
    return [](StringView input) -> Result<char> {
        if (!input.empty() && std::isdigit(static_cast<unsigned char>(input[0]))) {
            return {input[0], input.substr(1)};
        }
        Result<char> result;
        result.value = Optional<char>();
        result.remaining = input;
        return result;
    };
}

// 基础解析器：匹配单个字母
ParserFn<char> alpha() {
    return [](StringView input) -> Result<char> {
        if (!input.empty() && std::isalpha(static_cast<unsigned char>(input[0]))) {
            return {input[0], input.substr(1)};
        }
        Result<char> result;
        result.value = Optional<char>();
        result.remaining = input;
        return result;
    };
}

// 基础解析器：匹配十六进制无符号32位整数
ParserFn<uint32_t> hex_u32() {
    return [](StringView input) -> Result<uint32_t> {
          if (input.empty()) {
              Result<uint32_t> result;
              result.value = Optional<uint32_t>();
              result.remaining = input;
              return result;
        }
        
        uint32_t result = 0;
        size_t i = 0;
        
        // 处理可选的0x前缀
        if (input.size() >= 2 && input[0] == '0' && (input[1] == 'x' || input[1] == 'X')) {
            i = 2;
        }
        
        if (i >= input.size()) {
              Result<uint32_t> result;
              result.value = Optional<uint32_t>();
              result.remaining = input;
              return result;
        }
        
        for (; i < input.size(); ++i) {
            char c = input[i];
            uint32_t value;
            
            if (c >= '0' && c <= '9') {
                value = c - '0';
            } else if (c >= 'a' && c <= 'f') {
                value = 10 + (c - 'a');
            } else if (c >= 'A' && c <= 'F') {
                value = 10 + (c - 'A');
            } else {
                break;
            }
            
            // 检查溢出
            if (result > (UINT32_MAX - value) / 16) {
                Result<uint32_t> result;
                result.value = Optional<uint32_t>();
                result.remaining = input;
                return result;
            }
            
            result = (result << 4) | value;
        }
        
        if (i == (input.size() >= 2 && input[0] == '0' && (input[1] == 'x' || input[1] == 'X')) ? 2 : 0) {
            Result<uint32_t> result;
            result.value = Optional<uint32_t>();
            result.remaining = input;
            return result;
        }
        
        return {result, input.substr(i)};
    };
}

// 基础解析器：匹配小端无符号16位整数
ParserFn<uint16_t> le_u16() {
    return [](StringView input) -> Result<uint16_t> {
        if (input.size() < 2) {
            Result<uint16_t> result;
            result.value = Optional<uint16_t>();
            result.remaining = input;
            return result;
        }
        
        uint16_t value = static_cast<uint16_t>(static_cast<unsigned char>(input[0])) |
                        (static_cast<uint16_t>(static_cast<unsigned char>(input[1])) << 8);
        
        return {value, input.substr(2)};
    };
}

// 宏定义：快速创建解析器lambda
#define PARSER_LAMBDA(T, body) \
    [](StringView input) -> Parser::Result<T> { \
        body \
    }

} // namespace Parser

#endif // PARSER_H