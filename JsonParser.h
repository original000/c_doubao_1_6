#ifndef JSONPARSER_H
#define JSONPARSER_H

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <stdexcept>
#include <cctype>
#include <sstream>
#include <fstream>

// JSON值类型枚举
enum class JsonType {
    NULL_VALUE,
    BOOLEAN,
    NUMBER,
    STRING,
    ARRAY,
    OBJECT
};

// JSON值基类
class JsonValue {
public:
    virtual ~JsonValue() = default;
    virtual JsonType getType() const = 0;
    virtual void* getValue() const = 0;
    virtual std::string toString() const = 0;
};

// JSON空值
class JsonNull : public JsonValue {
public:
    JsonType getType() const override { return JsonType::NULL_VALUE; }
    void* getValue() const override { return nullptr; }
    std::string toString() const override { return "null"; }
};

// JSON布尔值
class JsonBoolean : public JsonValue {
private:
    bool value;
public:
    JsonBoolean(bool val) : value(val) {}
    JsonType getType() const override { return JsonType::BOOLEAN; }
    void* getValue() const override { return const_cast<bool*>(&value); }
    bool getBoolValue() const { return value; }
    std::string toString() const override { return value ? "true" : "false"; }
};

// JSON数字
class JsonNumber : public JsonValue {
private:
    double value;
public:
    JsonNumber(double val) : value(val) {}
    JsonType getType() const override { return JsonType::NUMBER; }
    void* getValue() const override { return const_cast<double*>(&value); }
    double getDoubleValue() const { return value; }
    std::string toString() const override {
        std::stringstream ss;
        ss << value;
        return ss.str();
    }
};

// JSON字符串
class JsonString : public JsonValue {
private:
    std::string value;
public:
    JsonString(const std::string& val) : value(val) {}
    JsonType getType() const override { return JsonType::STRING; }
    void* getValue() const override { return const_cast<std::string*>(&value); }
    const std::string& getStringValue() const { return value; }
    std::string toString() const override { return '"' + value + '"'; }
};

// JSON数组
class JsonArray : public JsonValue {
private:
    std::vector<std::shared_ptr<JsonValue>> elements;
public:
    JsonArray() = default;
    JsonType getType() const override { return JsonType::ARRAY; }
    void* getValue() const override { return const_cast<std::vector<std::shared_ptr<JsonValue>>*>(&elements); }
    
    void addElement(std::shared_ptr<JsonValue> element) {
        elements.push_back(element);
    }
    
    size_t size() const {
        return elements.size();
    }
    
    std::shared_ptr<JsonValue> operator[](size_t index) const {
        if (index >= elements.size()) {
            throw std::out_of_range("JSON array index out of range");
        }
        return elements[index];
    }
    
    std::string toString() const override {
        std::string result = "[";
        for (size_t i = 0; i < elements.size(); ++i) {
            if (i > 0) result += ", ";
            result += elements[i]->toString();
        }
        result += "]";
        return result;
    }
};

// JSON对象
class JsonObject : public JsonValue {
private:
    std::map<std::string, std::shared_ptr<JsonValue>> properties;
public:
    JsonObject() = default;
    JsonType getType() const override { return JsonType::OBJECT; }
    void* getValue() const override { return const_cast<std::map<std::string, std::shared_ptr<JsonValue>>*>(&properties); }
    
    void setProperty(const std::string& name, std::shared_ptr<JsonValue> value) {
        properties[name] = value;
    }
    
    bool hasProperty(const std::string& name) const {
        return properties.find(name) != properties.end();
    }
    
    std::shared_ptr<JsonValue> getProperty(const std::string& name) const {
        auto it = properties.find(name);
        if (it == properties.end()) {
            throw std::runtime_error("Property not found: " + name);
        }
        return it->second;
    }
    
    std::string toString() const override {
        std::string result = "{";
        bool first = true;
        for (const auto& pair : properties) {
            if (!first) result += ", ";
            result += std::string("\"") + pair.first + std::string("\": ") + pair.second->toString();
            first = false;
        }
        result += '}';
        return result;
    }
};

// JSON解析器类
class JsonParser {
private:
    std::string json;
    size_t pos;
public:
    // 默认构造函数
    JsonParser() : pos(0) {}
    
    void skipWhitespace() {
        while (pos < json.size() && std::isspace(json[pos])) {
            ++pos;
        }
    }
    
    std::shared_ptr<JsonValue> parseValue();
    std::shared_ptr<JsonValue> parseObject();
    std::shared_ptr<JsonValue> parseArray();
    std::shared_ptr<JsonValue> parseString();
    std::shared_ptr<JsonValue> parseNumber();
    std::shared_ptr<JsonValue> parseBoolean();
    std::shared_ptr<JsonValue> parseNull();
    
    std::string readString() {
        std::string result;
        ++pos; // 跳过开始的引号
        
        while (pos < json.size() && json[pos] != '"') {
            if (json[pos] == '\\') {
                ++pos; // 跳过转义字符
                if (pos >= json.size()) {
                    throw std::runtime_error("Unexpected end of string");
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
                    default: result += json[pos]; break;
                }
            } else {
                result += json[pos];
            }
            ++pos;
        }
        
        if (pos >= json.size() || json[pos] != '"') {
            throw std::runtime_error("Expected closing quote");
        }
        ++pos; // 跳过结束的引号
        
        return result;
    }
    
    double readNumber() {
        size_t start = pos;
        
        // 读取数字
        while (pos < json.size() && 
               (std::isdigit(json[pos]) || json[pos] == '.' || 
                json[pos] == '+' || json[pos] == '-' || json[pos] == 'e' || json[pos] == 'E')) {
            ++pos;
        }
        
        std::string numStr = json.substr(start, pos - start);
        try {
            return std::stod(numStr);
        } catch (...) {
            throw std::runtime_error("Invalid number format: " + numStr);
        }
    }

public:
    // 从字符串构造
    JsonParser(const std::string& jsonStr) : json(jsonStr), pos(0) {}
    
    std::shared_ptr<JsonValue> parse() {
        skipWhitespace();
        if (pos >= json.size()) {
            throw std::runtime_error("Empty JSON");
        }
        
        std::shared_ptr<JsonValue> result = parseValue();
        
        skipWhitespace();
        if (pos < json.size()) {
            throw std::runtime_error("Unexpected characters after JSON value");
        }
        
        return result;
    }
    
    // 从JSON对象加载状态机
    static std::shared_ptr<JsonObject> parseFromFile(const std::string& filePath);
};

// 解析器方法实现
inline std::shared_ptr<JsonValue> JsonParser::parseValue() {
    skipWhitespace();
    
    if (pos >= json.size()) {
        throw std::runtime_error("Unexpected end of input");
    }
    
    char current = json[pos];
    
    if (current == '{') {
        return parseObject();
    } else if (current == '[') {
        return parseArray();
    } else if (current == '"') {
        return parseString();
    } else if (current == 't' || current == 'f') {
        return parseBoolean();
    } else if (current == 'n') {
        return parseNull();
    } else if (std::isdigit(current) || current == '-' || current == '+') {
        return parseNumber();
    } else {
        throw std::runtime_error(std::string("Unexpected character: ") + current);
    }
}

inline std::shared_ptr<JsonValue> JsonParser::parseObject() {
    std::shared_ptr<JsonObject> obj = std::make_shared<JsonObject>();
    ++pos; // 跳过 '{'
    
    skipWhitespace();
    if (pos < json.size() && json[pos] == '}') {
        ++pos; // 空对象
        return obj;
    }
    
    while (pos < json.size()) {
        skipWhitespace();
        if (pos >= json.size() || json[pos] != '"') {
            throw std::runtime_error("Expected property name");
        }
        
        std::string name = readString();
        
        skipWhitespace();
        if (pos >= json.size() || json[pos] != ':') {
            throw std::runtime_error("Expected colon after property name");
        }
        ++pos;
        
        std::shared_ptr<JsonValue> value = parseValue();
        obj->setProperty(name, value);
        
        skipWhitespace();
        if (pos >= json.size()) {
            throw std::runtime_error("Unexpected end of object");
        }
        
        if (json[pos] == '}') {
            ++pos;
            return obj;
        } else if (json[pos] == ',') {
            ++pos;
        } else {
            throw std::runtime_error("Expected comma or closing brace");
        }
    }
    
    throw std::runtime_error("Unclosed object");
}

inline std::shared_ptr<JsonValue> JsonParser::parseArray() {
    std::shared_ptr<JsonArray> arr = std::make_shared<JsonArray>();
    ++pos; // 跳过 '['
    
    skipWhitespace();
    if (pos < json.size() && json[pos] == ']') {
        ++pos; // 空数组
        return arr;
    }
    
    while (pos < json.size()) {
        std::shared_ptr<JsonValue> value = parseValue();
        arr->addElement(value);
        
        skipWhitespace();
        if (pos >= json.size()) {
            throw std::runtime_error("Unexpected end of array");
        }
        
        if (json[pos] == ']') {
            ++pos;
            return arr;
        } else if (json[pos] == ',') {
            ++pos;
        } else {
            throw std::runtime_error("Expected comma or closing bracket");
        }
    }
    
    throw std::runtime_error("Unclosed array");
}

inline std::shared_ptr<JsonValue> JsonParser::parseString() {
    return std::make_shared<JsonString>(readString());
}

inline std::shared_ptr<JsonValue> JsonParser::parseNumber() {
    return std::make_shared<JsonNumber>(readNumber());
}

inline std::shared_ptr<JsonValue> JsonParser::parseBoolean() {
    if (json.substr(pos, 4) == "true") {
        pos += 4;
        return std::make_shared<JsonBoolean>(true);
    } else if (json.substr(pos, 5) == "false") {
        pos += 5;
        return std::make_shared<JsonBoolean>(false);
    } else {
        throw std::runtime_error("Invalid boolean value");
    }
}

inline std::shared_ptr<JsonValue> JsonParser::parseNull() {
    if (json.substr(pos, 4) == "null") {
        pos += 4;
        return std::make_shared<JsonNull>();
    } else {
        throw std::runtime_error("Invalid null value");
    }
}

// 从文件解析JSON
inline std::shared_ptr<JsonObject> JsonParser::parseFromFile(const std::string& filePath) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        throw std::runtime_error("Could not open file: " + filePath);
    }
    
    std::stringstream buffer;
    buffer << file.rdbuf();
    file.close();
    
    JsonParser parser(buffer.str());
    std::shared_ptr<JsonValue> root = parser.parse();
    
    if (root->getType() != JsonType::OBJECT) {
        throw std::runtime_error("Root element must be an object");
    }
    
    return std::dynamic_pointer_cast<JsonObject>(root);
}

#endif // JSONPARSER_H
