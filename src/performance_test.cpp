/**
 * performance_test.cpp
 * BAW美式期权定价性能测试
 * 对比C++实现的计算速度
 */

#include <iostream>
#include <iomanip>
#include <chrono>
#include <vector>
#include "baw.h"

using namespace std;
using namespace std::chrono;

int main() {
    cout << "=== BAW美式期权性能测试 ===" << endl;
    
    // 测试参数
    const int NUM_CALCULATIONS = 10000;  // 计算10000次
    
    vector<double> prices;
    prices.reserve(NUM_CALCULATIONS);
    
    cout << "\n测试配置：" << endl;
    cout << "计算次数: " << NUM_CALCULATIONS << endl;
    cout << "参数: S=100, K=100, T=1, r=0.05, sigma=0.20, b=0" << endl;
    
    // 预热（避免第一次调用的初始化开销）
    cout << "\n预热..." << endl;
    for (int i = 0; i < 100; i++) {
        bawAmericanOption(100.0, 100.0, 1.0, 0.05, 0.20, 0.0, "C");
    }
    
    // 测试看涨期权
    cout << "\n开始测试看涨期权..." << endl;
    auto start = high_resolution_clock::now();
    
    for (int i = 0; i < NUM_CALCULATIONS; i++) {
        double price = bawAmericanOption(100.0, 100.0, 1.0, 0.05, 0.20, 0.0, "C");
        prices.push_back(price);
    }
    
    auto end = high_resolution_clock::now();
    auto duration = duration_cast<milliseconds>(end - start);
    
    cout << "完成！" << endl;
    cout << "\n结果：" << endl;
    cout << fixed << setprecision(4);
    cout << "期权价格: " << prices[0] << endl;
    cout << "总耗时: " << duration.count() << " 毫秒" << endl;
    cout << "平均每次: " << (double)duration.count() / NUM_CALCULATIONS << " 毫秒" << endl;
    cout << "每秒计算次数: " << (int)(NUM_CALCULATIONS * 1000.0 / duration.count()) << endl;
    
    // 测试看跌期权
    prices.clear();
    cout << "\n开始测试看跌期权..." << endl;
    start = high_resolution_clock::now();
    
    for (int i = 0; i < NUM_CALCULATIONS; i++) {
        double price = bawAmericanOption(100.0, 100.0, 1.0, 0.05, 0.20, 0.0, "P");
        prices.push_back(price);
    }
    
    end = high_resolution_clock::now();
    duration = duration_cast<milliseconds>(end - start);
    
    cout << "完成！" << endl;
    cout << "\n结果：" << endl;
    cout << "期权价格: " << prices[0] << endl;
    cout << "总耗时: " << duration.count() << " 毫秒" << endl;
    cout << "平均每次: " << (double)duration.count() / NUM_CALCULATIONS << " 毫秒" << endl;
    cout << "每秒计算次数: " << (int)(NUM_CALCULATIONS * 1000.0 / duration.count()) << endl;
    
    // 测试不同参数组合
    cout << "\n=== 批量测试不同参数 ===" << endl;
    prices.clear();
    int combinations = 0;
    
    start = high_resolution_clock::now();
    
    for (double S = 80.0; S <= 120.0; S += 5.0) {
        for (double K = 90.0; K <= 110.0; K += 5.0) {
            for (double T = 0.25; T <= 1.0; T += 0.25) {
                double price = bawAmericanOption(S, K, T, 0.05, 0.20, 0.0, "C");
                prices.push_back(price);
                combinations++;
            }
        }
    }
    
    end = high_resolution_clock::now();
    duration = duration_cast<milliseconds>(end - start);
    
    cout << "测试组合数: " << combinations << endl;
    cout << "总耗时: " << duration.count() << " 毫秒" << endl;
    cout << "平均每次: " << (double)duration.count() / combinations << " 毫秒" << endl;
    
    cout << "\n✓ 性能测试完成！" << endl;
    cout << "\n请运行Python版本进行对比..." << endl;
    
    return 0;
}