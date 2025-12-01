#include "LockProfiler.h"
#include <fstream>
#include <algorithm>
#include <iostream>
#include <map>

// 为了简单起见，我们这里实现一个简化版的json类
class json {
public:
    enum class value_t { object, array, string, number_integer, number_unsigned, number_float, boolean, null };
    
    json() : type_(value_t::null) {}
    json(const std::string& s) : type_(value_t::string), string_value_(s) {}
    json(int64_t i) : type_(value_t::number_integer), integer_value_(i) {}
    json(uint64_t u) : type_(value_t::number_unsigned), unsigned_value_(u) {}
    json(double d) : type_(value_t::number_float), float_value_(d) {}
    json(bool b) : type_(value_t::boolean), boolean_value_(b) {}
    
    static json object() { json j; j.type_ = value_t::object; return j; }
    static json array() { json j; j.type_ = value_t::array; return j; }
    
    json& operator[](const std::string& key) {
        if (type_ != value_t::object) {
            type_ = value_t::object;
            object_value_.clear();
        }
        return object_value_[key];
    }
    
    void push_back(const json& value) {
        if (type_ != value_t::array) {
            type_ = value_t::array;
            array_value_.clear();
        }
        array_value_.push_back(value);
    }
    
    std::string dump(int indent = -1) const {
        std::stringstream ss;
        dump_to(ss, indent, 0);
        return ss.str();
    }
    
    // 公开array_value_以便于检查是否为空
    std::vector<json> array_value_;
    
private:
    value_t type_;
    std::string string_value_;
    int64_t integer_value_;
    uint64_t unsigned_value_;
    double float_value_;
    bool boolean_value_;
    std::map<std::string, json> object_value_;
    
    void dump_to(std::stringstream& ss, int indent, int level) const {
        switch (type_) {
            case value_t::object: {
                ss << "{";
                if (indent >= 0) ss << std::endl;
                bool first = true;
                for (const auto& pair : object_value_) {
                    if (!first) {
                        ss << ",";
                        if (indent >= 0) ss << std::endl;
                    }
                    if (indent >= 0) ss << std::string(level + indent, ' ');
                    ss << '"' << pair.first << '"' << ": ";
                    pair.second.dump_to(ss, indent, level + indent);
                    first = false;
                }
                if (indent >= 0) {
                    ss << std::endl << std::string(level, ' ');
                }
                ss << '}';
                break;
            }
            case value_t::array: {
                ss << "[";
                if (indent >= 0) ss << std::endl;
                bool first_arr = true;
                for (const auto& item : array_value_) {
                    if (!first_arr) {
                        ss << ",";
                        if (indent >= 0) ss << std::endl;
                    }
                    if (indent >= 0) ss << std::string(level + indent, ' ');
                    item.dump_to(ss, indent, level + indent);
                    first_arr = false;
                }
                if (indent >= 0) {
                    ss << std::endl << std::string(level, ' ');
                }
                ss << ']';
                break;
            }
            case value_t::string: {
                ss << '"';
                for (char c : string_value_) {
                    switch (c) {
                        case '\\': ss << "\\\\";
                            break;
                        case '"': ss << "\\\"";
                            break;
                        case '\n': ss << "\\n";
                            break;
                        case '\r': ss << "\\r";
                            break;
                        case '\t': ss << "\\t";
                            break;
                        default:
                            ss << c;
                    }
                }
                ss << '"';
                break;
            }
            case value_t::number_integer: {
                ss << integer_value_;
                break;
            }
            case value_t::number_unsigned: {
                ss << unsigned_value_;
                break;
            }
            case value_t::number_float: {
                ss << float_value_;
                break;
            }
            case value_t::boolean: {
                ss << (boolean_value_ ? "true" : "false");
                break;
            }
            case value_t::null: {
                ss << "null";
                break;
            }
            default:
                ss << "null";
                break;
        }
    }
};

LockProfiler* LockProfiler::instance = nullptr;

LockProfiler::LockProfiler() {}

LockProfiler::~LockProfiler() {
    if (isRunning) {
        stop();
    }
}

LockProfiler* LockProfiler::getInstance() {
    static std::mutex instanceMutex;
    if (!instance) {
        std::lock_guard<std::mutex> lock(instanceMutex);
        if (!instance) {
            instance = new LockProfiler();
        }
    }
    return instance;
}

void LockProfiler::start() {
    if (!isRunning.exchange(true)) {
        profilerThread = std::thread(&LockProfiler::profilerLoop, this);
    }
}

void LockProfiler::stop() {
    if (isRunning.exchange(false)) {
        {   
            std::lock_guard<std::mutex> lock(stopMutex);
            stopCondition.notify_one();
        }
        if (profilerThread.joinable()) {
            profilerThread.join();
        }
        exportFlamegraph();
    }
}

void LockProfiler::profilerLoop() {
    std::unique_lock<std::mutex> lock(stopMutex);
    while (isRunning) {
        sampleLocks();
        analyzeContention();
        stopCondition.wait_for(lock, std::chrono::milliseconds(SAMPLE_INTERVAL_MS));
    }
}

void LockProfiler::sampleLocks() {
    // 在这个简化版本中，我们主要通过recordLockAcquisition和recordLockRelease来跟踪
    // 实际的周期性采样可以通过枚举进程中的所有线程并检查它们持有的锁来实现
    // 但这需要更复杂的Windows API调用
}

void LockProfiler::analyzeContention() {
    // 分析逻辑已经在recordWaitStart和recordWaitEnd中实现
}

void LockProfiler::recordLockAcquisition(const void* lockAddress) {
    std::lock_guard<std::mutex> lock(mapMutex);
    auto& lockInfo = lockMap[lockAddress];
    lockInfo.isLocked = true;
    lockInfo.ownerThreadId = std::this_thread::get_id();
    lockInfo.acquisitionTime = std::chrono::high_resolution_clock::now();
    lockInfo.stackTrace = StackWalker::getStackTraceString(2); // 跳过内部调用
}

void LockProfiler::recordLockRelease(const void* lockAddress) {
    std::lock_guard<std::mutex> lock(mapMutex);
    auto it = lockMap.find(lockAddress);
    if (it != lockMap.end()) {
        it->second.isLocked = false;
    }
}

void LockProfiler::recordWaitStart(const void* lockAddress) {
    // 这里可以记录等待开始的时间，但在ProfiledMutex中已经实现了更精确的计时
}

void LockProfiler::recordWaitEnd(const void* lockAddress, int64_t waitTime) {
    std::lock_guard<std::mutex> lock(mapMutex);
    auto& lockInfo = lockMap[lockAddress];
    lockInfo.contentionCount++;
    lockInfo.totalWaitTime += waitTime;
}

void LockProfiler::exportFlamegraph(const std::string& filename) {
    std::lock_guard<std::mutex> lock(mapMutex);
    
    // 创建简单的火焰图JSON格式
    json root;
    root["name"] = "root";
    root["value"] = json(static_cast<int64_t>(0));
    json children = json::array();
    
    for (const auto& pair : lockMap) {
        const void* lockAddress = pair.first;
        const LockInfo& info = pair.second;
        
        if (info.contentionCount > 0) {
            json node;
            std::stringstream ss;
            ss << "Lock@0x" << std::hex << lockAddress;
            ss << " (contention: " << info.contentionCount << ", avg wait: " 
               << (info.totalWaitTime / info.contentionCount) << "μs)";
            node["name"] = ss.str();
            node["value"] = json(static_cast<int64_t>(info.contentionCount.load()));
            
            // 添加调用栈信息
            json stackChildren = json::array();
            std::istringstream stackStream(info.stackTrace);
            std::string line;
            
            while (std::getline(stackStream, line)) {
                if (!line.empty()) {
                    json stackNode;
                    stackNode["name"] = line;
                    stackNode["value"] = json(static_cast<int64_t>(1));
                    stackChildren.push_back(stackNode);
                }
            }
            
            if (!stackChildren.array_value_.empty()) {
                node["children"] = stackChildren;
            }
            
            children.push_back(node);
        }
    }
    
    if (!children.array_value_.empty()) {
        root["children"] = children;
    }
    
    // 输出JSON到文件
    std::ofstream file(filename);
    if (file.is_open()) {
        file << root.dump(2);
        file.close();
        std::cout << "Flamegraph exported to " << filename << std::endl;
    } else {
        std::cerr << "Failed to open file: " << filename << std::endl;
    }
}