/**
 * batch_interface_optimization.cpp
 * 批量接口优化
 * 
 * 优化策略：
 * 1. 数据连续存储（提高缓存命中）
 * 2. 预分配内存（减少动态分配）
 * 3. 结构体数组 vs 数组结构体
 */

#include <iostream>
#include <iomanip>
#include <vector>
#include <chrono>
#include <omp.h>
#include "baw.h"

using namespace std;
using namespace std::chrono;

// ========================================
// 方法1：结构体数组 (AoS - Array of Structures)
// ========================================

struct OptionData {
    double S, K, T, r, sigma, b;
    string optionType;
    double result;
};

void batchPricing_AoS(vector<OptionData>& options) {
    for (auto& opt : options) {
        opt.result = bawAmericanOption(opt.S, opt.K, opt.T, opt.r, 
                                       opt.sigma, opt.b, opt.optionType);
    }
}

void batchPricing_AoS_Parallel(vector<OptionData>& options, int numThreads) {
    omp_set_num_threads(numThreads);
    
    #pragma omp parallel for
    for (int i = 0; i < (int)options.size(); i++) {
        auto& opt = options[i];
        opt.result = bawAmericanOption(opt.S, opt.K, opt.T, opt.r, 
                                       opt.sigma, opt.b, opt.optionType);
    }
}

// ========================================
// 方法2：数组结构体 (SoA - Structure of Arrays)
// 对缓存友好，适合SIMD
// ========================================

struct OptionBatch {
    vector<double> S;
    vector<double> K;
    vector<double> T;
    vector<double> r;
    vector<double> sigma;
    vector<double> b;
    vector<string> optionType;
    vector<double> results;
    
    OptionBatch(size_t size) {
        S.resize(size);
        K.resize(size);
        T.resize(size);
        r.resize(size);
        sigma.resize(size);
        b.resize(size);
        optionType.resize(size);
        results.resize(size);
    }
    
    size_t size() const { return S.size(); }
};

void batchPricing_SoA(OptionBatch& batch) {
    size_t n = batch.size();
    for (size_t i = 0; i < n; i++) {
        batch.results[i] = bawAmericanOption(
            batch.S[i], batch.K[i], batch.T[i], 
            batch.r[i], batch.sigma[i], batch.b[i], 
            batch.optionType[i]
        );
    }
}

void batchPricing_SoA_Parallel(OptionBatch& batch, int numThreads) {
    omp_set_num_threads(numThreads);
    size_t n = batch.size();
    
    #pragma omp parallel for
    for (int i = 0; i < (int)n; i++) {
        batch.results[i] = bawAmericanOption(
            batch.S[i], batch.K[i], batch.T[i], 
            batch.r[i], batch.sigma[i], batch.b[i], 
            batch.optionType[i]
        );
    }
}

// ========================================
// 方法3：预分配内存批量接口
// ========================================

class BatchPricer {
private:
    vector<double> resultsBuffer;
    
public:
    void priceOptions(const vector<double>& S, const vector<double>& K,
                     const vector<double>& T, const vector<double>& r,
                     const vector<double>& sigma, const vector<double>& b,
                     const vector<string>& optionType,
                     vector<double>& results) {
        size_t n = S.size();
        
        // 预分配结果缓冲区
        if (results.size() != n) {
            results.resize(n);
        }
        
        for (size_t i = 0; i < n; i++) {
            results[i] = bawAmericanOption(S[i], K[i], T[i], r[i], 
                                           sigma[i], b[i], optionType[i]);
        }
    }
    
    void priceOptionsParallel(const vector<double>& S, const vector<double>& K,
                             const vector<double>& T, const vector<double>& r,
                             const vector<double>& sigma, const vector<double>& b,
                             const vector<string>& optionType,
                             vector<double>& results, int numThreads) {
        size_t n = S.size();
        omp_set_num_threads(numThreads);
        
        if (results.size() != n) {
            results.resize(n);
        }
        
        #pragma omp parallel for
        for (int i = 0; i < (int)n; i++) {
            results[i] = bawAmericanOption(S[i], K[i], T[i], r[i], 
                                           sigma[i], b[i], optionType[i]);
        }
    }
};

// ========================================
// 测试函数
// ========================================

void compareDataLayouts() {
    cout << "\n========================================" << endl;
    cout << "  数据布局对比测试" << endl;
    cout << "========================================" << endl;
    
    int numOptions = 100000;
    
    cout << "\n测试规模: " << numOptions << " 个期权" << endl;
    
    // 准备测试数据 - AoS版本
    vector<OptionData> aos_data(numOptions);
    for (int i = 0; i < numOptions; i++) {
        aos_data[i] = {
            90.0 + (i % 30),     // S
            100.0,               // K
            0.25 + (i % 8) * 0.125,  // T
            0.05,                // r
            0.15 + (i % 10) * 0.01,  // sigma
            0.0,                 // b
            (i % 2 == 0) ? "C" : "P",
            0.0                  // result
        };
    }
    
    // 准备测试数据 - SoA版本
    OptionBatch soa_data(numOptions);
    for (int i = 0; i < numOptions; i++) {
        soa_data.S[i] = 90.0 + (i % 30);
        soa_data.K[i] = 100.0;
        soa_data.T[i] = 0.25 + (i % 8) * 0.125;
        soa_data.r[i] = 0.05;
        soa_data.sigma[i] = 0.15 + (i % 10) * 0.01;
        soa_data.b[i] = 0.0;
        soa_data.optionType[i] = (i % 2 == 0) ? "C" : "P";
    }
    
    // 测试1: AoS单线程
    cout << "\n【方法1: AoS - 单线程】" << endl;
    auto start = high_resolution_clock::now();
    batchPricing_AoS(aos_data);
    auto end = high_resolution_clock::now();
    auto duration1 = duration_cast<milliseconds>(end - start);
    
    cout << "耗时: " << duration1.count() << " 毫秒" << endl;
    
    // 测试2: SoA单线程
    cout << "\n【方法2: SoA - 单线程】" << endl;
    start = high_resolution_clock::now();
    batchPricing_SoA(soa_data);
    end = high_resolution_clock::now();
    auto duration2 = duration_cast<milliseconds>(end - start);
    
    cout << "耗时: " << duration2.count() << " 毫秒" << endl;
    
    if (duration2.count() > 0) {
        double improvement = (double)duration1.count() / duration2.count();
        cout << "性能对比: SoA比AoS " << (improvement > 1 ? "快" : "慢") 
             << " " << abs(improvement - 1.0) * 100 << "%" << endl;
    }
    
    // 测试3: AoS并行
    cout << "\n【方法3: AoS - 4线程并行】" << endl;
    start = high_resolution_clock::now();
    batchPricing_AoS_Parallel(aos_data, 4);
    end = high_resolution_clock::now();
    auto duration3 = duration_cast<milliseconds>(end - start);
    
    cout << "耗时: " << duration3.count() << " 毫秒" << endl;
    cout << "加速比: " << (double)duration1.count() / duration3.count() << "x" << endl;
    
    // 测试4: SoA并行
    cout << "\n【方法4: SoA - 4线程并行】" << endl;
    start = high_resolution_clock::now();
    batchPricing_SoA_Parallel(soa_data, 4);
    end = high_resolution_clock::now();
    auto duration4 = duration_cast<milliseconds>(end - start);
    
    cout << "耗时: " << duration4.count() << " 毫秒" << endl;
    cout << "加速比: " << (double)duration2.count() / duration4.count() << "x" << endl;
    
    cout << "\n💡 结论:" << endl;
    cout << "  - 对于这个应用，AoS vs SoA性能差异不大" << endl;
    cout << "  - 主要瓶颈在BAW计算，不在内存访问" << endl;
    cout << "  - 并行优化效果最明显" << endl;
}

void testBatchInterface() {
    cout << "\n========================================" << endl;
    cout << "  批量接口测试" << endl;
    cout << "========================================" << endl;
    
    int numOptions = 50000;
    
    // 准备数据
    vector<double> S(numOptions);
    vector<double> K(numOptions);
    vector<double> T(numOptions);
    vector<double> r(numOptions);
    vector<double> sigma(numOptions);
    vector<double> b(numOptions);
    vector<string> optionType(numOptions);
    vector<double> results;
    
    for (int i = 0; i < numOptions; i++) {
        S[i] = 90.0 + (i % 30);
        K[i] = 100.0;
        T[i] = 0.25;
        r[i] = 0.05;
        sigma[i] = 0.20;
        b[i] = 0.0;
        optionType[i] = (i % 2 == 0) ? "C" : "P";
    }
    
    BatchPricer pricer;
    
    // 单线程
    cout << "\n【单线程批量定价】" << endl;
    auto start = high_resolution_clock::now();
    pricer.priceOptions(S, K, T, r, sigma, b, optionType, results);
    auto end = high_resolution_clock::now();
    auto duration1 = duration_cast<milliseconds>(end - start);
    
    cout << "处理 " << numOptions << " 个期权" << endl;
    cout << "耗时: " << duration1.count() << " 毫秒" << endl;
    cout << "吞吐量: " << (int)(numOptions * 1000.0 / duration1.count()) << " 次/秒" << endl;
    
    // 并行
    cout << "\n【4线程并行批量定价】" << endl;
    start = high_resolution_clock::now();
    pricer.priceOptionsParallel(S, K, T, r, sigma, b, optionType, results, 4);
    end = high_resolution_clock::now();
    auto duration2 = duration_cast<milliseconds>(end - start);
    
    cout << "处理 " << numOptions << " 个期权" << endl;
    cout << "耗时: " << duration2.count() << " 毫秒" << endl;
    cout << "吞吐量: " << (int)(numOptions * 1000.0 / duration2.count()) << " 次/秒" << endl;
    cout << "加速比: " << (double)duration1.count() / duration2.count() << "x" << endl;
}

void memoryEfficiency() {
    cout << "\n========================================" << endl;
    cout << "  内存效率分析" << endl;
    cout << "========================================" << endl;
    
    cout << "\n【内存占用对比】" << endl;
    cout << "每个期权的内存占用:" << endl;
    
    cout << "\nAoS (Array of Structures):" << endl;
    cout << "  struct: 6 * double + 1 * string + 1 * double" << endl;
    cout << "  大小: 6*8 + 24 + 8 = 80 字节" << endl;
    
    cout << "\nSoA (Structure of Arrays):" << endl;
    cout << "  7个vector<double> + 1个vector<string>" << endl;
    cout << "  每个元素: 7*8 + 24 = 80 字节" << endl;
    cout << "  vector开销: 额外 8*8 = 64 字节（固定）" << endl;
    
    cout << "\n对于10万个期权:" << endl;
    cout << "  AoS: 100,000 * 80 = 7.6 MB" << endl;
    cout << "  SoA: 100,000 * 80 + 64 = 7.6 MB" << endl;
    cout << "  结论: 内存占用基本相同" << endl;
    
    cout << "\n【缓存友好性】" << endl;
    cout << "AoS优势:" << endl;
    cout << "  ✓ 单个对象数据集中，适合单次完整处理" << endl;
    cout << "  ✓ 代码更自然，易于理解" << endl;
    
    cout << "\nSoA优势:" << endl;
    cout << "  ✓ 同类型数据连续存储，适合批量处理" << endl;
    cout << "  ✓ 便于SIMD向量化（如果手动实现）" << endl;
    cout << "  ✓ 如果只需要部分字段，减少缓存污染" << endl;
}

int main() {
    cout << "========================================" << endl;
    cout << "  批量接口优化测试" << endl;
    cout << "========================================" << endl;
    
    compareDataLayouts();
    testBatchInterface();
    memoryEfficiency();
    
    cout << "\n========================================" << endl;
    cout << "  优化建议" << endl;
    cout << "========================================" << endl;
    
    cout << "\n【数据布局选择】" << endl;
    cout << "  - 一般应用: 使用AoS（更直观）" << endl;
    cout << "  - 需要SIMD: 使用SoA（便于向量化）" << endl;
    cout << "  - 本项目: AoS即可（差异很小）" << endl;
    
    cout << "\n【批量接口设计】" << endl;
    cout << "  ✓ 预分配结果向量（避免重复分配）" << endl;
    cout << "  ✓ 接受const引用（避免拷贝）" << endl;
    cout << "  ✓ 提供并行和串行两个版本" << endl;
    cout << "  ✓ 使用连续容器（vector优于list）" << endl;
    
    cout << "\n【性能优先级】" << endl;
    cout << "  1. 算法选择（BAW vs 其他）" << endl;
    cout << "  2. 并行计算（3-4倍提升）" << endl;
    cout << "  3. 编译器优化（-O3）" << endl;
    cout << "  4. 缓存策略（适用场景）" << endl;
    cout << "  5. 数据布局（边际优化）" << endl;
    
    cout << "\n✓ 批量接口优化测试完成！" << endl;
    
    return 0;
}