#ifndef STACKWALKER_H
#define STACKWALKER_H

#include <windows.h>
#include <DbgHelp.h>
#include <string>
#include <vector>
#include <sstream>

// #pragma comment(lib, "Dbghelp.lib") // 在Makefile中链接

class StackFrame {
public:
    std::string moduleName;
    std::string functionName;
    DWORD64 address;
    DWORD lineNumber;
    std::string fileName;

    StackFrame() : address(0), lineNumber(0) {}

    std::string toString() const {
        std::stringstream ss;
        if (!functionName.empty()) {
            ss << functionName;
        } else {
            ss << "0x" << std::hex << address;
        }
        if (!fileName.empty() && lineNumber > 0) {
            ss << " (" << fileName << ":" << lineNumber << ")";
        } else if (!moduleName.empty()) {
            ss << " [" << moduleName << "]";
        }
        return ss.str();
    }
};

class StackWalker {
public:
    static std::vector<StackFrame> captureStackTrace(DWORD skipFrames = 0) {
        std::vector<StackFrame> frames;
        const int MAX_FRAMES = 64;
        void* stack[MAX_FRAMES];
        
        // 获取栈帧地址
        USHORT framesFilled = CaptureStackBackTrace(skipFrames + 1, MAX_FRAMES, stack, NULL);
        
        // 初始化符号处理
        SymInitialize(GetCurrentProcess(), NULL, TRUE);
        
        for (USHORT i = 0; i < framesFilled; ++i) {
            StackFrame frame;
            
            // 获取符号信息
            DWORD64 displacement64;
            SYMBOL_INFO* symbol = (SYMBOL_INFO*)malloc(sizeof(SYMBOL_INFO) + 256 * sizeof(char));
            symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
            symbol->MaxNameLen = 255;
            
            if (SymFromAddr(GetCurrentProcess(), (DWORD64)stack[i], &displacement64, symbol)) {
                frame.functionName = symbol->Name;
                frame.address = symbol->Address;
            }
            
            // 获取行号信息
            IMAGEHLP_LINE64 lineInfo;
            lineInfo.SizeOfStruct = sizeof(IMAGEHLP_LINE64);
            DWORD displacement;
            
            if (SymGetLineFromAddr64(GetCurrentProcess(), (DWORD64)stack[i], &displacement, &lineInfo)) {
                frame.fileName = lineInfo.FileName;
                frame.lineNumber = lineInfo.LineNumber;
            }
            
            // 获取模块信息
            HMODULE hModule;
            if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                                 (LPCSTR)stack[i], &hModule)) {
                CHAR moduleName[MAX_PATH];
                if (GetModuleFileNameA(hModule, moduleName, MAX_PATH)) {
                    frame.moduleName = moduleName;
                }
                FreeLibrary(hModule);
            }
            
            frames.push_back(frame);
            free(symbol);
        }
        
        SymCleanup(GetCurrentProcess());
        return frames;
    }

    static std::string getStackTraceString(DWORD skipFrames = 0) {
        std::vector<StackFrame> frames = captureStackTrace(skipFrames + 1);
        std::stringstream ss;
        
        for (size_t i = 0; i < frames.size(); ++i) {
            ss << "#" << i << " " << frames[i].toString() << std::endl;
        }
        
        return ss.str();
    }
};

#endif // STACKWALKER_H