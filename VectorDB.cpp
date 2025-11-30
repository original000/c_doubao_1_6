#include "VectorDB.h"
#include <algorithm>
#include <cmath>

VectorDB::VectorDB(SimilarityType simType) : similarity_type_(simType) {
}

VectorDB::~VectorDB() {
    clear();
}

void VectorDB::insert(const float* vector, int64_t id) {
    vectors_.emplace_back(vector, id);
}

std::vector<SearchResult> VectorDB::search_topk(const float* query_vector, size_t k) {
    if (vectors_.empty() || k == 0) {
        return {};
    }
    
    // 为余弦相似度预先计算查询向量的模长
    float query_norm = 1.0f;
    if (similarity_type_ == SimilarityType::COSINE) {
        query_norm = calculate_norm(query_vector);
        if (query_norm < 1e-8f) {
            query_norm = 1.0f; // 防止除零
        }
    }
    
    // 存储所有结果
    std::vector<SearchResult> results;
    results.reserve(vectors_.size());
    
    // 遍历所有向量并计算相似度
    for (size_t i = 0; i < vectors_.size(); ++i) {
        // 预取下一个向量数据到缓存
        if (i + 1 < vectors_.size()) {
            prefetch(&vectors_[i + 1]);
        }
        
        const VectorData& vec_data = vectors_[i];
        float score = calculate_similarity(query_vector, vec_data.vector);
        
        // 对于余弦相似度，需要除以查询向量的模长
        if (similarity_type_ == SimilarityType::COSINE) {
            float vec_norm = calculate_norm(vec_data.vector);
            if (vec_norm < 1e-8f) {
                vec_norm = 1.0f;
            }
            score /= (query_norm * vec_norm);
        }
        
        results.emplace_back(vec_data.id, score);
    }
    
    // 排序并返回前k个结果
    std::sort(results.begin(), results.end());
    
    if (k < results.size()) {
        results.resize(k);
    }
    
    return results;
}

size_t VectorDB::size() const {
    return vectors_.size();
}

void VectorDB::clear() {
    vectors_.clear();
    vectors_.shrink_to_fit();
}

void VectorDB::set_similarity_type(SimilarityType simType) {
    similarity_type_ = simType;
}

SimilarityType VectorDB::get_similarity_type() const {
    return similarity_type_;
}

float VectorDB::calculate_inner_product(const float* a, const float* b) const {
    float sum = 0.0f;
    
    // 手动循环展开，每次处理4个元素
    size_t i = 0;
    const size_t limit = VECTOR_DIM - (VECTOR_DIM % 4);
    
    // 预取数据
    prefetch(a);
    prefetch(b);
    
    // 展开的循环部分
    for (; i < limit; i += 4) {
        // 预取下一批数据
        prefetch(a + i + 64); // 提前预取更多数据以充分利用缓存
        prefetch(b + i + 64);
        
        sum += a[i] * b[i] + 
               a[i + 1] * b[i + 1] + 
               a[i + 2] * b[i + 2] + 
               a[i + 3] * b[i + 3];
    }
    
    // 处理剩余元素
    for (; i < VECTOR_DIM; ++i) {
        sum += a[i] * b[i];
    }
    
    return sum;
}

float VectorDB::calculate_norm(const float* vec) const {
    float sum_sq = 0.0f;
    
    // 手动循环展开，每次处理4个元素
    size_t i = 0;
    const size_t limit = VECTOR_DIM - (VECTOR_DIM % 4);
    
    // 预取数据
    prefetch(vec);
    
    // 展开的循环部分
    for (; i < limit; i += 4) {
        // 预取下一批数据
        prefetch(vec + i + 64);
        
        sum_sq += vec[i] * vec[i] + 
                 vec[i + 1] * vec[i + 1] + 
                 vec[i + 2] * vec[i + 2] + 
                 vec[i + 3] * vec[i + 3];
    }
    
    // 处理剩余元素
    for (; i < VECTOR_DIM; ++i) {
        sum_sq += vec[i] * vec[i];
    }
    
    return std::sqrt(sum_sq);
}

float VectorDB::calculate_cosine_similarity(const float* a, const float* b) const {
    return calculate_inner_product(a, b);
}

float VectorDB::calculate_similarity(const float* a, const float* b) const {
    switch (similarity_type_) {
        case SimilarityType::INNER_PRODUCT:
            return calculate_inner_product(a, b);
        case SimilarityType::COSINE:
            return calculate_cosine_similarity(a, b);
        default:
            return 0.0f;
    }
}

void VectorDB::prefetch(const void* addr) const {
    // 使用编译器内置函数进行预取
    #if defined(__GNUC__) || defined(__clang__)
        __builtin_prefetch(addr, 0, 0);
    #endif
}
