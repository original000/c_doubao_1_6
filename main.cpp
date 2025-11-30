#include "AhoCorasick.h"
#include <iostream>
#include <chrono>
#include <random>
#include <algorithm>
#include <iomanip>

// 生成模拟恶意特征规则
std::vector<std::string> generateMaliciousPatterns(int count) {
    std::vector<std::string> patterns;
    patterns.reserve(count);

    // 基础恶意字符串
    std::vector<std::string> base_patterns = {
        "her.exe", "rundll32", "powershell -e", "cmd.exe", "regsvr32",
        "mshta.exe", "wscript.exe", "cscript.exe", "certutil.exe", "bitsadmin",
        "netsh", "whoami", "ipconfig", "/bypass", "-encodedcommand",
        "Invoke-Mimikatz", "-nop", "-w hidden", "ShellExecute", "VirtualAlloc",
        "CreateProcess", "GetCurrentProcess", "WriteProcessMemory", "malware",
        "virus", "trojan", "ransomware", "keylogger", "backdoor",
        "payload", "exploit", "vulnerability", "worm", "spyware"
    };

    // 随机数生成器
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> pattern_dist(0, base_patterns.size() - 1);
    std::uniform_int_distribution<> length_dist(5, 20);
    std::uniform_int_distribution<> suffix_dist(1, 3);
    std::uniform_int_distribution<> char_dist(0, 25);

    // 生成一些固定的基础规则
    for (const auto& base : base_patterns) {
        patterns.push_back(base);
    }

    // 生成更多随机组合的规则
    while (patterns.size() < count) {
        std::string pattern;
        
        // 随机选择基础模式或生成新字符串
        if (patterns.size() % 3 == 0) {
            // 随机字符串
            int len = length_dist(gen);
            for (int i = 0; i < len; ++i) {
                pattern += 'a' + char_dist(gen);
            }
            // 添加一些特殊字符
            if (pattern.size() > 3) {
                pattern += ".exe";
            }
        } else {
            // 基于基础模式进行变体
            std::string base = base_patterns[pattern_dist(gen)];
            pattern = base;
            
            // 添加随机后缀
            int suffix_len = suffix_dist(gen);
            for (int i = 0; i < suffix_len; ++i) {
                pattern += '0' + (char_dist(gen) % 10);
            }
        }
        
        // 避免重复
        if (std::find(patterns.begin(), patterns.end(), pattern) == patterns.end()) {
            patterns.push_back(pattern);
        }
    }

    return patterns;
}

// 生成测试文本
std::string generateTestText() {
    return "This is a test of malicious code detection. "
           "The system found powershell -encodedcommand in the process. "
           "Also detected cmd.exe and regsvr32 running with suspicious parameters. "
           "The malware attempted to use rundll32 to bypass security controls. "
           "HER.EXE was found in an unusual location (case insensitive test).";
}

int main() {
    std::cout << "=== IDS Rule Matching Engine (Aho-Corasick) ===\n" << std::endl;

    // 创建AhoCorasick实例，不区分大小写
    AhoCorasick ac(false);

    // 生成并添加2000条恶意特征规则
    std::cout << "Generating 2000 malicious patterns..." << std::endl;
    auto patterns = generateMaliciousPatterns(2000);
    
    std::cout << "Adding patterns to Aho-Corasick automaton..." << std::endl;
    auto start_time = std::chrono::high_resolution_clock::now();
    for (const auto& pattern : patterns) {
        ac.addPattern(pattern);
    }
    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
    
    std::cout << "Added " << ac.getPatternCount() << " patterns in " << duration.count() << " ms" << std::endl;

    // 构建自动机
    std::cout << "Building automaton..." << std::endl;
    start_time = std::chrono::high_resolution_clock::now();
    ac.build();
    end_time = std::chrono::high_resolution_clock::now();
    duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
    std::cout << "Automaton built in " << duration.count() << " ms" << std::endl;

    // 生成测试文本
    std::string test_text = generateTestText();
    std::cout << "\nTest text: " << test_text << std::endl;

    // 执行匹配
    std::cout << "\nPerforming matching..." << std::endl;
    start_time = std::chrono::high_resolution_clock::now();
    auto results = ac.match(test_text);
    end_time = std::chrono::high_resolution_clock::now();
    auto micro_duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);

    // 显示匹配结果
    std::cout << "Found " << results.size() << " matches in " << micro_duration.count() << " μs" << std::endl;
    std::cout << "\nMatch details:" << std::endl;
    std::cout << "-------------------------------------------------" << std::endl;
    std::cout << "| Rule ID | Start | End | Pattern               |" << std::endl;
    std::cout << "-------------------------------------------------" << std::endl;
    
    for (const auto& result : results) {
        std::cout << "| " << std::setw(7) << result.rule_id 
                  << " | " << std::setw(5) << result.start_pos 
                  << " | " << std::setw(3) << result.end_pos 
                  << " | " << std::setw(22) << std::left << result.pattern.substr(0, 22) 
                  << " |" << std::endl;
    }
    std::cout << "-------------------------------------------------" << std::endl;

    // 简单的性能测试
    std::cout << "\n=== Performance Test ===" << std::endl;
    const int TEST_ITERATIONS = 1000;
    std::string long_text = test_text;
    // 扩展测试文本以增加长度
    for (int i = 0; i < 5; ++i) {
        long_text += test_text;
    }

    start_time = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < TEST_ITERATIONS; ++i) {
        ac.match(long_text);
    }
    end_time = std::chrono::high_resolution_clock::now();
    duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
    
    std::cout << "Completed " << TEST_ITERATIONS << " matching operations on text of length " 
              << long_text.size() << " in " << duration.count() << " ms" << std::endl;
    std::cout << "Average time per match: " 
              << static_cast<double>(duration.count()) / TEST_ITERATIONS << " ms" << std::endl;

    std::cout << "\nIDS Rule Matching Engine test completed successfully!" << std::endl;
    return 0;
}