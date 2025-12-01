#ifndef STACK_TRACE_WIN_H
#define STACK_TRACE_WIN_H

#include <Windows.h>
#include <string>
#include <vector>
#include <sstream>

class StackTraceWin {
public:
    StackTraceWin(int skipFrames = 1) {
        const int MAX_FRAMES = 10;
        void* callStack[MAX_FRAMES];
        USHORT frames = CaptureStackBackTrace(skipFrames, MAX_FRAMES, callStack, nullptr);
        
        // 简化版本：只保存地址，不进行符号解析，避免性能问题
        for (USHORT i = 0; i < frames; i++) {
            std::stringstream ss;
            ss << "0x" << std::hex << reinterpret_cast<uintptr_t>(callStack[i]);
            stack_.push_back(ss.str());
        }
    }
    
    ~StackTraceWin() {}
    
    std::string toString() const {
        std::stringstream ss;
        for (size_t i = 0; i < stack_.size(); i++) {
            ss << "#" << i << " " << stack_[i];
            if (i < stack_.size() - 1) {
                ss << std::endl;
            }
        }
        return ss.str();
    }
    
    bool operator==(const StackTraceWin& other) const {
        return stack_ == other.stack_;
    }
    
    size_t hash() const {
        size_t h = 0;
        for (const auto& frame : stack_) {
            h ^= std::hash<std::string>{}(frame) + 0x9e3779b9 + (h << 6) + (h >> 2);
        }
        return h;
    }
    
    size_t size() const {
        return stack_.size();
    }
    
    const std::vector<std::string>& getStack() const {
        return stack_;
    }
    
private:
    std::vector<std::string> stack_;
};

namespace std {
    template<> struct hash<StackTraceWin> {
        size_t operator()(const StackTraceWin& trace) const {
            return trace.hash();
        }
    };
}

#endif // STACK_TRACE_WIN_H