#include "AhoCorasick.h"

AhoCorasick::AhoCorasick(bool case_sensitive) : 
    root(new Node()), 
    case_sensitive(case_sensitive), 
    is_built(false) {
}

AhoCorasick::~AhoCorasick() {
    freeNode(root);
}

char AhoCorasick::transformChar(char c) const {
    if (!case_sensitive) {
        return std::tolower(static_cast<unsigned char>(c));
    }
    return c;
}

int AhoCorasick::addPattern(const std::string& pattern) {
    if (pattern.empty()) {
        return -1;  // 空模式串不添加
    }

    // 重置构建状态，因为添加了新的模式
    is_built = false;

    // 保存模式串并获取ID
    int pattern_id = patterns.size();
    patterns.push_back(pattern);

    // 插入到Trie树中
    Node* current = root;
    for (char original_char : pattern) {
        char c = transformChar(original_char);
        if (current->children.find(c) == current->children.end()) {
            current->children[c] = new Node();
        }
        current = current->children[c];
    }
    current->is_end = true;
    current->output_patterns.push_back(pattern_id);

    return pattern_id;
}

void AhoCorasick::build() {
    if (is_built) {
        return;  // 已经构建过了
    }

    buildFailurePointers();
    is_built = true;
}

void AhoCorasick::buildFailurePointers() {
    std::queue<Node*> q;

    // 根节点的所有直接子节点的fail指针指向根节点
    for (auto& pair : root->children) {
        Node* child = pair.second;
        child->fail = root;
        q.push(child);
    }

    // BFS构建其他节点的失败指针
    while (!q.empty()) {
        Node* current = q.front();
        q.pop();

        for (auto& pair : current->children) {
            char c = pair.first;
            Node* child = pair.second;
            q.push(child);

            // 寻找失败指针
            Node* fail_node = current->fail;
            while (fail_node != nullptr && fail_node->children.find(c) == fail_node->children.end()) {
                fail_node = fail_node->fail;
            }

            if (fail_node == nullptr) {
                child->fail = root;
            } else {
                child->fail = fail_node->children[c];
                // 合并输出链表
                child->output_patterns.insert(child->output_patterns.end(), 
                                            child->fail->output_patterns.begin(), 
                                            child->fail->output_patterns.end());
            }
        }
    }
}

std::vector<AhoCorasick::MatchResult> AhoCorasick::match(const std::string& text) {
    std::vector<MatchResult> results;
    
    if (!is_built) {
        build();  // 如果还没构建，先构建自动机
    }

    Node* current = root;
    for (size_t i = 0; i < text.size(); ++i) {
        char c = transformChar(text[i]);

        // 沿着失败指针回溯，直到找到匹配的子节点或到达根节点
        while (current != root && current->children.find(c) == current->children.end()) {
            current = current->fail;
        }

        // 如果有匹配的子节点，移动到该子节点
        if (current->children.find(c) != current->children.end()) {
            current = current->children[c];
        }

        // 检查是否有匹配的模式串
        if (!current->output_patterns.empty()) {
            for (int pattern_id : current->output_patterns) {
                const std::string& pattern = patterns[pattern_id];
                size_t start_pos = i - pattern.size() + 1;
                results.emplace_back(pattern_id, start_pos, i, pattern);
            }
        }
    }

    return results;
}

size_t AhoCorasick::getPatternCount() const {
    return patterns.size();
}

void AhoCorasick::freeNode(Node* node) {
    if (node == nullptr) {
        return;
    }
    for (auto& pair : node->children) {
        freeNode(pair.second);
    }
    delete node;
}