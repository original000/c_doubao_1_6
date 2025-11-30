#ifndef AHO_CORASICK_H
#define AHO_CORASICK_H

#include <string>
#include <vector>
#include <unordered_map>
#include <queue>
#include <algorithm>

class AhoCorasick {
public:
    struct MatchResult {
        int rule_id;           // 规则ID
        size_t start_pos;      // 匹配起始位置
        size_t end_pos;        // 匹配结束位置
        std::string pattern;   // 匹配的模式串

        MatchResult(int id, size_t start, size_t end, const std::string& p)
            : rule_id(id), start_pos(start), end_pos(end), pattern(p) {}
    };

    AhoCorasick(bool case_sensitive = false);
    ~AhoCorasick();

    // 添加规则，返回规则ID
    int addPattern(const std::string& pattern);
    
    // 构建自动机（失败指针和输出链表）
    void build();
    
    // 匹配文本，返回所有匹配结果
    std::vector<MatchResult> match(const std::string& text);
    
    // 获取已添加的模式数量
    size_t getPatternCount() const;

private:
    struct Node {
        std::unordered_map<char, Node*> children;  // 子节点
        Node* fail;                               // 失败指针
        std::vector<int> output_patterns;          // 输出链表，存储匹配的规则ID
        bool is_end;                              // 是否是模式串的结束节点

        Node() : fail(nullptr), is_end(false) {}
    };

    Node* root;                                  // 根节点
    std::vector<std::string> patterns;           // 存储所有模式串
    bool case_sensitive;                         // 是否区分大小写
    bool is_built;                               // 是否已构建自动机

    // 转换字符（处理大小写敏感性）
    char transformChar(char c) const;
    
    // 构建失败指针
    void buildFailurePointers();
    
    // 释放节点内存
    void freeNode(Node* node);
};

#endif // AHO_CORASICK_H