#pragma once
#include <vector>
#include <cstdint>
#include <memory>
#include <string>
#include <iostream>
#include <chrono>

// 向量维度定义
constexpr size_t VECTOR_DIM = 128;

// 相似度类型枚举
enum class SimilarityType {
    INNER_PRODUCT,
    COSINE
};

// 向量和ID对结构
struct VectorData {
    float vector[VECTOR_DIM];
    int64_t id;
    
    // 构造函数
    VectorData() : id(0) {
        for (size_t i = 0; i < VECTOR_DIM; ++i) {
            vector[i] = 0.0f;
        }
    }
    
    VectorData(const float* vec, int64_t vecId) : id(vecId) {
        for (size_t i = 0; i < VECTOR_DIM; ++i) {
            vector[i] = vec[i];
        }
    }
};

// 查询结果结构
struct SearchResult {
    int64_t id;
    float score;
    
    SearchResult(int64_t vecId = 0, float vecScore = 0.0f) 
        : id(vecId), score(vecScore) {}
    
    // 用于排序，分数越高越相似
    bool operator<(const SearchResult& other) const {
        return score > other.score; // 降序排列
    }
};

class VectorDB {
public:
    // 构造函数和析构函数
    VectorDB(SimilarityType simType = SimilarityType::INNER_PRODUCT);
    ~VectorDB();
    
    // 禁止拷贝和移动
    VectorDB(const VectorDB&) = delete;
    VectorDB& operator=(const VectorDB&) = delete;
    VectorDB(VectorDB&&) = delete;
    VectorDB& operator=(VectorDB&&) = delete;
    
    // 插入向量
    void insert(const float* vector, int64_t id);
    
    // 查询最相似的k个向量
    std::vector<SearchResult> search_topk(const float* query_vector, size_t k);
    
    // 获取数据库中向量数量
    size_t size() const;
    
    // 清空数据库
    void clear();
    
    // 设置相似度类型
    void set_similarity_type(SimilarityType simType);
    
    // 获取相似度类型
    SimilarityType get_similarity_type() const;
    
private:
    // 存储向量数据
    std::vector<VectorData> vectors_;
    
    // 相似度类型
    SimilarityType similarity_type_;
    
    // 计算两个向量的内积
    float calculate_inner_product(const float* a, const float* b) const;
    
    // 计算向量的模长
    float calculate_norm(const float* vec) const;
    
    // 计算两个向量的余弦相似度
    float calculate_cosine_similarity(const float* a, const float* b) const;
    
    // 计算两个向量的相似度（根据设置的类型）
    float calculate_similarity(const float* a, const float* b) const;
    
    // 预取数据
    void prefetch(const void* addr) const;
};
