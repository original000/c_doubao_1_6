#include "VectorDB.h"
#include <random>
#include <iostream>
#include <iomanip>
#include <chrono>

// 生成随机浮点数
float generate_random_float(float min = -1.0f, float max = 1.0f) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_real_distribution<float> dist(min, max);
    return dist(gen);
}

// 生成随机向量
void generate_random_vector(float* vec, size_t dim) {
    for (size_t i = 0; i < dim; ++i) {
        vec[i] = generate_random_float();
    }
}

// 压测函数
void benchmark() {
    const size_t NUM_VECTORS = 500;
    const size_t NUM_QUERIES = 100;
    const size_t TOP_K = 10;
    
    std::cout << "=== 向量数据库性能测试 ===\n";
    std::cout << "向量维度: " << VECTOR_DIM << "\n";
    std::cout << "插入向量数: " << NUM_VECTORS << "\n";
    std::cout << "查询次数: " << NUM_QUERIES << "\n";
    std::cout << "Top-K: " << TOP_K << "\n";
    std::cout << "\n";
    
    // 测试内积相似度
    { 
        VectorDB db_inner(SimilarityType::INNER_PRODUCT);
        
        // 生成并插入随机向量
        std::cout << "[内积相似度模式]\n";
        std::cout << "插入向量中...\n";
        
        auto start_insert = std::chrono::high_resolution_clock::now();
        float vectors[NUM_VECTORS][VECTOR_DIM];
        
        for (size_t i = 0; i < NUM_VECTORS; ++i) {
            generate_random_vector(vectors[i], VECTOR_DIM);
            db_inner.insert(vectors[i], static_cast<int64_t>(i));
        }
        
        auto end_insert = std::chrono::high_resolution_clock::now();
        auto insert_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_insert - start_insert).count();
        
        std::cout << "插入完成，耗时: " << insert_time << " ms\n";
        std::cout << "开始执行查询测试...\n";
        
        // 执行查询测试
        float total_query_time = 0.0f;
        
        for (size_t q = 0; q < NUM_QUERIES; ++q) {
            // 生成随机查询向量
            float query_vector[VECTOR_DIM];
            generate_random_vector(query_vector, VECTOR_DIM);
            
            // 执行查询并计时
            auto start_query = std::chrono::high_resolution_clock::now();
            auto results = db_inner.search_topk(query_vector, TOP_K);
            auto end_query = std::chrono::high_resolution_clock::now();
            
            // 累加查询时间
            auto query_time = std::chrono::duration_cast<std::chrono::microseconds>(end_query - start_query).count();
            total_query_time += query_time;
            
            // 每10次查询打印一次
            if ((q + 1) % 10 == 0) {
                std::cout << "  查询 " << (q + 1) << "/" << NUM_QUERIES << " 完成\n";
                
                // 打印当前查询的部分结果
                std::cout << "  前3个结果: " << std::endl;
                for (size_t i = 0; i < std::min(size_t(3), results.size()); ++i) {
                    std::cout << "    ID: " << results[i].id << ", Score: " << std::fixed << std::setprecision(6) << results[i].score << std::endl;
                }
            }
        }
        
        // 计算平均查询时间
        float avg_query_time = total_query_time / NUM_QUERIES;
        std::cout << "查询完成！\n";
        std::cout << "平均查询时间: " << std::fixed << std::setprecision(2) << avg_query_time << " μs\n";
        std::cout << "\n";
    }
    
    // 测试余弦相似度
    { 
        VectorDB db_cosine(SimilarityType::COSINE);
        
        // 生成并插入随机向量
        std::cout << "[余弦相似度模式]\n";
        std::cout << "插入向量中...\n";
        
        auto start_insert = std::chrono::high_resolution_clock::now();
        float vectors[NUM_VECTORS][VECTOR_DIM];
        
        for (size_t i = 0; i < NUM_VECTORS; ++i) {
            generate_random_vector(vectors[i], VECTOR_DIM);
            db_cosine.insert(vectors[i], static_cast<int64_t>(i));
        }
        
        auto end_insert = std::chrono::high_resolution_clock::now();
        auto insert_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_insert - start_insert).count();
        
        std::cout << "插入完成，耗时: " << insert_time << " ms\n";
        std::cout << "开始执行查询测试...\n";
        
        // 执行查询测试
        float total_query_time = 0.0f;
        
        for (size_t q = 0; q < NUM_QUERIES; ++q) {
            // 生成随机查询向量
            float query_vector[VECTOR_DIM];
            generate_random_vector(query_vector, VECTOR_DIM);
            
            // 执行查询并计时
            auto start_query = std::chrono::high_resolution_clock::now();
            auto results = db_cosine.search_topk(query_vector, TOP_K);
            auto end_query = std::chrono::high_resolution_clock::now();
            
            // 累加查询时间
            auto query_time = std::chrono::duration_cast<std::chrono::microseconds>(end_query - start_query).count();
            total_query_time += query_time;
            
            // 每10次查询打印一次
            if ((q + 1) % 10 == 0) {
                std::cout << "  查询 " << (q + 1) << "/" << NUM_QUERIES << " 完成\n";
                
                // 打印当前查询的部分结果
                std::cout << "  前3个结果: " << std::endl;
                for (size_t i = 0; i < std::min(size_t(3), results.size()); ++i) {
                    std::cout << "    ID: " << results[i].id << ", Score: " << std::fixed << std::setprecision(6) << results[i].score << std::endl;
                }
            }
        }
        
        // 计算平均查询时间
        float avg_query_time = total_query_time / NUM_QUERIES;
        std::cout << "查询完成！\n";
        std::cout << "平均查询时间: " << std::fixed << std::setprecision(2) << avg_query_time << " μs\n";
    }
    
    std::cout << "\n=== 性能测试结束 ===\n";
}

int main() {
    try {
        benchmark();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "错误: " << e.what() << std::endl;
        return 1;
    }
}
