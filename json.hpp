#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <typeinfo>
#include <type_traits>
#include <stdexcept>
#include <sstream>
#include <iomanip>

namespace json {

enum class ValueType {
    Null,
    Boolean,
    Number,
    String,
    Array,
    Object
};

class Value {
public:
    // 构造函数
    Value() : type_(ValueType::Null) {}
    Value(std::nullptr_t) : type_(ValueType::Null) {}
    Value(bool b) : type_(ValueType::Boolean), bool_value_(b) {}
    Value(int i) : type_(ValueType::Number), number_value_(i) {}
    Value(double d) : type_(ValueType::Number), number_value_(d) {}
    Value(const std::string& s) : type_(ValueType::String), string_value_(s) {}
    Value(const char* s) : type_(ValueType::String), string_value_(s) {}
    Value(const Value& other) {
        copyFrom(other);
    }
    Value(Value&& other) noexcept {
        moveFrom(std::move(other));
    }
    
    // 赋值操作符
    Value& operator=(const Value& other) {
        if (this != &other) {
            clear();
            copyFrom(other);
        }
        return *this;
    }
    
    Value& operator=(Value&& other) noexcept {
        if (this != &other) {
            clear();
            moveFrom(std::move(other));
        }
        return *this;
    }
    
    ~Value() {
        clear();
    }
    
    // 类型检查
    bool isNull() const { return type_ == ValueType::Null; }
    bool isBoolean() const { return type_ == ValueType::Boolean; }
    bool isNumber() const { return type_ == ValueType::Number; }
    bool isString() const { return type_ == ValueType::String; }
    bool isArray() const { return type_ == ValueType::Array; }
    bool isObject() const { return type_ == ValueType::Object; }
    
    // 类型转换
    bool asBool() const {
        checkType(ValueType::Boolean);
        return bool_value_;
    }
    
    double asNumber() const {
        checkType(ValueType::Number);
        return number_value_;
    }
    
    int asInt() const {
        checkType(ValueType::Number);
        return static_cast<int>(number_value_);
    }
    
    const std::string& asString() const {
        checkType(ValueType::String);
        return string_value_;
    }
    
    // 数组操作
    Value& operator[](size_t index) {
        checkType(ValueType::Array);
        if (index >= array_value_.size()) {
            array_value_.resize(index + 1);
        }
        return array_value_[index];
    }
    
    const Value& operator[](size_t index) const {
        checkType(ValueType::Array);
        if (index >= array_value_.size()) {
            throw std::out_of_range("Index out of range");
        }
        return array_value_[index];
    }
    
    size_t size() const {
        if (isArray()) return array_value_.size();
        if (isObject()) return object_value_.size();
        throw std::logic_error("Cannot get size of non-container type");
    }
    
    void push_back(const Value& value) {
        if (!isArray()) {
            clear();
            type_ = ValueType::Array;
        }
        array_value_.push_back(value);
    }
    
    void push_back(Value&& value) {
        if (!isArray()) {
            clear();
            type_ = ValueType::Array;
        }
        array_value_.push_back(std::move(value));
    }
    
    // 对象操作
    Value& operator[](const std::string& key) {
        if (!isObject()) {
            clear();
            type_ = ValueType::Object;
        }
        return object_value_[key];
    }
    
    const Value& operator[](const std::string& key) const {
        checkType(ValueType::Object);
        auto it = object_value_.find(key);
        if (it == object_value_.end()) {
            throw std::out_of_range("Key not found: " + key);
        }
        return it->second;
    }
    
    bool contains(const std::string& key) const {
        if (!isObject()) return false;
        return object_value_.find(key) != object_value_.end();
    }
    
    // 解析和序列化
    static Value parse(const std::string& json_str) {
        size_t pos = 0;
        return parseValue(json_str, pos);
    }
    
    std::string dump(int indent = -1) const {
        std::ostringstream oss;
        serialize(oss, indent, 0);
        return oss.str();
    }
    
private:
    ValueType type_;
    
    // 使用union或单独的成员变量存储不同类型的值
    bool bool_value_;
    double number_value_;
    std::string string_value_;
    std::vector<Value> array_value_;
    std::map<std::string, Value> object_value_;
    
    void clear() {
        switch (type_) {
            case ValueType::String:
                string_value_.clear();
                break;
            case ValueType::Array:
                array_value_.clear();
                break;
            case ValueType::Object:
                object_value_.clear();
                break;
            default:
                break;
        }
        type_ = ValueType::Null;
    }
    
    void copyFrom(const Value& other) {
        type_ = other.type_;
        switch (type_) {
            case ValueType::Boolean:
                bool_value_ = other.bool_value_;
                break;
            case ValueType::Number:
                number_value_ = other.number_value_;
                break;
            case ValueType::String:
                string_value_ = other.string_value_;
                break;
            case ValueType::Array:
                array_value_ = other.array_value_;
                break;
            case ValueType::Object:
                object_value_ = other.object_value_;
                break;
            default:
                break;
        }
    }
    
    void moveFrom(Value&& other) {
        type_ = other.type_;
        switch (type_) {
            case ValueType::Boolean:
                bool_value_ = other.bool_value_;
                break;
            case ValueType::Number:
                number_value_ = other.number_value_;
                break;
            case ValueType::String:
                string_value_ = std::move(other.string_value_);
                break;
            case ValueType::Array:
                array_value_ = std::move(other.array_value_);
                break;
            case ValueType::Object:
                object_value_ = std::move(other.object_value_);
                break;
            default:
                break;
        }
        other.type_ = ValueType::Null;
    }
    
    void checkType(ValueType expected) const {
        if (type_ != expected) {
            throw std::logic_error("Type mismatch");
        }
    }
    
    // JSON解析辅助函数
    static void skipWhitespace(const std::string& json, size_t& pos) {
        while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t' || json[pos] == '\n' || json[pos] == '\r')) {
            pos++;
        }
    }
    
    static Value parseValue(const std::string& json, size_t& pos) {
        skipWhitespace(json, pos);
        if (pos >= json.size()) {
            throw std::invalid_argument("Unexpected end of JSON");
        }
        
        char c = json[pos];
        if (c == '{') {
            return parseObject(json, pos);
        } else if (c == '[') {
            return parseArray(json, pos);
        } else if (c == '"') {
            return parseString(json, pos);
        } else if (c == 't') {
            return parseTrue(json, pos);
        } else if (c == 'f') {
            return parseFalse(json, pos);
        } else if (c == 'n') {
            return parseNull(json, pos);
        } else if (c == '-' || (c >= '0' && c <= '9')) {
            return parseNumber(json, pos);
        } else {
            throw std::invalid_argument("Unexpected character: " + std::string(1, c));
        }
    }
    
    static Value parseObject(const std::string& json, size_t& pos) {
        pos++; // skip '{'
        Value obj;
        obj.type_ = ValueType::Object;
        
        skipWhitespace(json, pos);
        if (pos < json.size() && json[pos] == '}') {
            pos++; // empty object
            return obj;
        }
        
        while (pos < json.size()) {
            skipWhitespace(json, pos);
            std::string key = parseString(json, pos).asString();
            
            skipWhitespace(json, pos);
            if (pos >= json.size() || json[pos] != ':') {
                throw std::invalid_argument("Expected ':' after key");
            }
            pos++;
            
            Value value = parseValue(json, pos);
            obj.object_value_[key] = std::move(value);
            
            skipWhitespace(json, pos);
            if (pos >= json.size()) {
                throw std::invalid_argument("Unexpected end of JSON");
            }
            
            if (json[pos] == '}') {
                pos++;
                return obj;
            } else if (json[pos] != ',') {
                throw std::invalid_argument("Expected ',' or '}'");
            }
            pos++;
        }
        
        throw std::invalid_argument("Unexpected end of JSON");
    }
    
    static Value parseArray(const std::string& json, size_t& pos) {
        pos++; // skip '['
        Value arr;
        arr.type_ = ValueType::Array;
        
        skipWhitespace(json, pos);
        if (pos < json.size() && json[pos] == ']') {
            pos++; // empty array
            return arr;
        }
        
        while (pos < json.size()) {
            Value value = parseValue(json, pos);
            arr.array_value_.push_back(std::move(value));
            
            skipWhitespace(json, pos);
            if (pos >= json.size()) {
                throw std::invalid_argument("Unexpected end of JSON");
            }
            
            if (json[pos] == ']') {
                pos++;
                return arr;
            } else if (json[pos] != ',') {
                throw std::invalid_argument("Expected ',' or ']'");
            }
            pos++;
        }
        
        throw std::invalid_argument("Unexpected end of JSON");
    }
    
    static Value parseString(const std::string& json, size_t& pos) {
        pos++; // skip '"'
        std::string result;
        
        while (pos < json.size() && json[pos] != '"') {
            if (json[pos] == '\\') {
                pos++;
                if (pos >= json.size()) {
                    throw std::invalid_argument("Unexpected end of string");
                }
                switch (json[pos]) {
                    case '"': result += '"'; break;
                    case '\\': result += '\\'; break;
                    case '/': result += '/'; break;
                    case 'b': result += '\b'; break;
                    case 'f': result += '\f'; break;
                    case 'n': result += '\n'; break;
                    case 'r': result += '\r'; break;
                    case 't': result += '\t'; break;
                    case 'u': {
                        // 简单的Unicode处理
                        pos++;
                        std::string hex = json.substr(pos, 4);
                        pos += 4;
                        try {
                            int code = std::stoi(hex, nullptr, 16);
                            if (code <= 0x7F) {
                                result += static_cast<char>(code);
                            } else {
                                // 简化处理，实际应该处理UTF-8编码
                                result += '?';
                            }
                        } catch (...) {
                            throw std::invalid_argument("Invalid Unicode escape");
                        }
                        break;
                    }
                    default:
                        throw std::invalid_argument("Invalid escape sequence");
                }
            } else {
                result += json[pos];
            }
            pos++;
        }
        
        if (pos >= json.size() || json[pos] != '"') {
            throw std::invalid_argument("Unexpected end of string");
        }
        pos++;
        
        return Value(result);
    }
    
    static Value parseTrue(const std::string& json, size_t& pos) {
        if (pos + 3 >= json.size() || json.substr(pos, 4) != "true") {
            throw std::invalid_argument("Invalid JSON value");
        }
        pos += 4;
        return Value(true);
    }
    
    static Value parseFalse(const std::string& json, size_t& pos) {
        if (pos + 4 >= json.size() || json.substr(pos, 5) != "false") {
            throw std::invalid_argument("Invalid JSON value");
        }
        pos += 5;
        return Value(false);
    }
    
    static Value parseNull(const std::string& json, size_t& pos) {
        if (pos + 3 >= json.size() || json.substr(pos, 4) != "null") {
            throw std::invalid_argument("Invalid JSON value");
        }
        pos += 4;
        return Value(nullptr);
    }
    
    static Value parseNumber(const std::string& json, size_t& pos) {
        size_t start = pos;
        
        // 处理负号
        if (json[pos] == '-') {
            pos++;
        }
        
        // 整数部分
        if (json[pos] == '0') {
            pos++;
        } else if (json[pos] >= '1' && json[pos] <= '9') {
            pos++;
            while (pos < json.size() && json[pos] >= '0' && json[pos] <= '9') {
                pos++;
            }
        } else {
            throw std::invalid_argument("Invalid number format");
        }
        
        // 小数部分
        bool hasFractional = false;
        if (pos < json.size() && json[pos] == '.') {
            hasFractional = true;
            pos++;
            if (pos >= json.size() || !(json[pos] >= '0' && json[pos] <= '9')) {
                throw std::invalid_argument("Invalid fractional part");
            }
            while (pos < json.size() && json[pos] >= '0' && json[pos] <= '9') {
                pos++;
            }
        }
        
        // 指数部分
        if (pos < json.size() && (json[pos] == 'e' || json[pos] == 'E')) {
            hasFractional = true;
            pos++;
            if (pos < json.size() && (json[pos] == '+' || json[pos] == '-')) {
                pos++;
            }
            if (pos >= json.size() || !(json[pos] >= '0' && json[pos] <= '9')) {
                throw std::invalid_argument("Invalid exponent part");
            }
            while (pos < json.size() && json[pos] >= '0' && json[pos] <= '9') {
                pos++;
            }
        }
        
        std::string numStr = json.substr(start, pos - start);
        try {
            if (hasFractional) {
                return Value(std::stod(numStr));
            } else {
                return Value(static_cast<double>(std::stoll(numStr)));
            }
        } catch (...) {
            throw std::invalid_argument("Invalid number: " + numStr);
        }
    }
    
    // 序列化辅助函数
    void serialize(std::ostream& os, int indent, int level) const {
        switch (type_) {
            case ValueType::Null: {
                os << "null";
                break;
            }
            case ValueType::Boolean: {
                os << (bool_value_ ? "true" : "false");
                break;
            }
            case ValueType::Number: {
                os << number_value_;
                // 序列化数字
                break;
            }
            case ValueType::String: {
                serializeString(os);
                break;
            }
            case ValueType::Array: {
                serializeArray(os, indent, level);
                break;
            }
            case ValueType::Object: {
                serializeObject(os, indent, level);
                break;
            }
        }
    }
    
    void serializeString(std::ostream& os) const {
        os << '"';
        for (char c : string_value_) {
            switch (c) {
                case '"': os << '\\' << '"';
                    break;
                case '\\': os << '\\' << '\\';
                    break;
                case '\b': os << '\\' << 'b';
                    break;
                case '\f': os << '\\' << 'f';
                    break;
                case '\n': os << '\\' << 'n';
                    break;
                case '\r': os << '\\' << 'r';
                    break;
                case '\t': os << '\\' << 't';
                    break;
                default:
                    if (c < 32 || c > 126) {
                        os << "\\u" << std::setw(4) << std::setfill('0') << std::hex << static_cast<int>(static_cast<unsigned char>(c));
                    } else {
                        os << c;
                    }
                    break;
            }
        }
        os << '"';
    }
    
    void serializeArray(std::ostream& os, int indent, int level) const {
        os << '[';
        if (indent >= 0) {
            level++;
        }
        
        bool first = true;
        for (const auto& value : array_value_) {
            if (!first) {
                os << ',';
            }
            first = false;
            
            if (indent >= 0) {
                os << '\n';
                os << std::string(indent * level, ' ');
            }
            
            value.serialize(os, indent, level);
        }
        
        if (indent >= 0) {
            level--;
            os << '\n';
            os << std::string(indent * level, ' ');
        }
        os << ']';
    }
    
    void serializeObject(std::ostream& os, int indent, int level) const {
        os << '{';
        if (indent >= 0) {
            level++;
        }
        
        bool first = true;
        for (const auto& pair : object_value_) {
            if (!first) {
                os << ',';
            }
            first = false;
            
            if (indent >= 0) {
                os << '\n';
                os << std::string(indent * level, ' ');
            }
            
            serializeString(os);
            os << (indent >= 0 ? " : " : ":");
            pair.second.serialize(os, indent, level);
        }
        
        if (indent >= 0) {
            level--;
            os << '\n';
            os << std::string(indent * level, ' ');
        }
        os << '}';
    }
};

} // namespace json