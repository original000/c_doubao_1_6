#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 最简单的内存泄漏测试程序，不使用类或复杂结构

// 全局变量来跟踪内存分配
#define MAX_ALLOCS 1000
void* allocations[MAX_ALLOCS];
size_t alloc_sizes[MAX_ALLOCS];
int alloc_count = 0;

// 自定义分配函数
void* my_malloc(size_t size) {
    void* ptr = malloc(size);
    if (ptr != NULL && alloc_count < MAX_ALLOCS) {
        allocations[alloc_count] = ptr;
        alloc_sizes[alloc_count] = size;
        alloc_count++;
    }
    return ptr;
}

// 自定义释放函数
void my_free(void* ptr) {
    // 查找并标记为已释放（简单版本中我们只是不处理，让泄漏检测更直接）
    // 在实际应用中应该移除记录
    free(ptr);
}

// 生成泄漏报告
void generate_leak_report() {
    FILE* file = fopen("simple_leak_report.txt", "w");
    if (file == NULL) {
        printf("无法创建报告文件\n");
        return;
    }

    fprintf(file, "=== 简易内存泄漏报告 ===\n\n");
    fprintf(file, "检测到 %d 处内存泄漏\n\n", alloc_count);
    
    size_t total_leaked = 0;
    for (int i = 0; i < alloc_count; i++) {
        fprintf(file, "#%d: 地址=%p, 大小=%zu 字节\n", 
                i+1, allocations[i], alloc_sizes[i]);
        total_leaked += alloc_sizes[i];
    }
    
    fprintf(file, "\n总共泄漏 %zu 字节\n", total_leaked);
    fclose(file);
    
    printf("泄漏报告已生成: simple_leak_report.txt\n");
}

int main() {
    printf("运行简易内存泄漏测试...\n");
    
    // 创建一些内存泄漏
    int* p1 = (int*)my_malloc(sizeof(int));
    *p1 = 42;
    
    char* p2 = (char*)my_malloc(100);
    strcpy(p2, "这是一个测试字符串");
    
    float* p3 = (float*)my_malloc(sizeof(float));
    *p3 = 3.14f;
    
    // 只释放一个，留下两个泄漏
    my_free(p1);
    
    // 生成报告
    generate_leak_report();
    
    printf("测试完成，请检查 simple_leak_report.txt 文件\n");
    return 0;
}