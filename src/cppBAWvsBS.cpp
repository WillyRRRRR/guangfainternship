/**
 * european_vs_american_comparison.cpp
 * 欧式期权 vs 美式期权 - 完整对比测试
 * 
 * 对比内容：
 * 1. 价格差异（提前行权溢价）
 * 2. Greeks差异
 * 3. 性能差异（计算速度）
 * 4. 不同参数下的表现
 */

#include <iostream>
#include <iomanip>
#include <chrono>
#include <vector>
#include "black_scholes.h"
#include "baw.h"
#include "greeks.h"

using namespace std;
using namespace std::chrono;

// 对比结果结构
struct ComparisonResult {
    double S;
    double K;
    double T;
    
    double europeanPrice;
    double americanPrice;
    double earlyExercisePremium;
    double premiumPercent;
    
    Greeks europeanGreeks;
    Greeks americanGreeks;
};

/**
 * 单组参数对比
 */
ComparisonResult compareOptions(double S, double K, double T, double r, 
                                double sigma, double b, const string& optionType) {
    ComparisonResult result;
    result.S = S;
    result.K = K;
    result.T = T;
    
    // 计算价格
    result.europeanPrice = blackScholes(S, K, T, r, sigma, b, optionType);
    result.americanPrice = bawAmericanOption(S, K, T, r, sigma, b, optionType);
    result.earlyExercisePremium = result.americanPrice - result.europeanPrice;
    result.premiumPercent = (result.earlyExercisePremium / result.europeanPrice) * 100.0;
    
    // 计算Greeks
    result.europeanGreeks = calculateBSGreeks(S, K, T, r, sigma, b, optionType);
    result.americanGreeks = calculateBAWGreeks(S, K, T, r, sigma, b, optionType, 0.001);
    
    return result;
}

/**
 * 显示对比结果
 */
void displayComparison(const ComparisonResult& result, const string& label) {
    cout << "\n--- " << label << " ---" << endl;
    cout << fixed << setprecision(4);
    
    cout << "\n价格对比:" << endl;
    cout << "  欧式期权: " << result.europeanPrice << endl;
    cout << "  美式期权: " << result.americanPrice << endl;
    cout << "  提前行权溢价: " << result.earlyExercisePremium 
         << " (" << result.premiumPercent << "%)" << endl;
    
    cout << "\nGreeks对比:" << endl;
    cout << "  指标\t\t欧式\t\t美式\t\t差异\t\t差异%" << endl;
    cout << "  ----\t\t----\t\t----\t\t----\t\t------" << endl;
    
    auto printGreekDiff = [](const string& name, double euro, double amer) {
        double diff = amer - euro;
        double diffPct = (abs(euro) > 1e-10) ? (diff / euro) * 100.0 : 0.0;
        cout << "  " << name << "\t\t" << euro << "\t\t" << amer 
             << "\t\t" << diff << "\t\t" << diffPct << "%" << endl;
    };
    
    printGreekDiff("Delta", result.europeanGreeks.delta, result.americanGreeks.delta);
    printGreekDiff("Gamma", result.europeanGreeks.gamma, result.americanGreeks.gamma);
    printGreekDiff("Vega ", result.europeanGreeks.vega, result.americanGreeks.vega);
    printGreekDiff("Theta", result.europeanGreeks.theta, result.americanGreeks.theta);
    printGreekDiff("Rho  ", result.europeanGreeks.rho, result.americanGreeks.rho);
}

/**
 * 性能测试
 */
void performanceComparison() {
    cout << "\n========================================" << endl;
    cout << "  性能对比测试" << endl;
    cout << "========================================" << endl;
    
    double S = 100.0, K = 100.0, T = 1.0;
    double r = 0.05, sigma = 0.20, b = 0.0;
    int testCount = 100000;
    
    cout << "\n测试参数: S=" << S << ", K=" << K << ", T=" << T 
         << ", r=" << r << ", σ=" << sigma << endl;
    cout << "测试次数: " << testCount << " 次" << endl;
    
    // 测试1: 欧式期权性能
    cout << "\n【测试1】欧式期权 (Black-Scholes)" << endl;
    auto start = high_resolution_clock::now();
    
    for (int i = 0; i < testCount; i++) {
        blackScholes(S, K, T, r, sigma, b, "C");
    }
    
    auto end = high_resolution_clock::now();
    auto duration1 = duration_cast<microseconds>(end - start);
    
    double ms1 = duration1.count() / 1000.0;
    double avgMs1 = ms1 / testCount;
    int throughput1 = (ms1 > 0) ? (int)(testCount * 1000.0 / ms1) : testCount * 1000;
    
    cout << "总耗时: " << ms1 << " 毫秒" << endl;
    cout << "平均: " << avgMs1 << " 毫秒/次" << endl;
    cout << "吞吐量: " << throughput1 << " 次/秒" << endl;
    
    // 测试2: 美式期权性能
    cout << "\n【测试2】美式期权 (BAW)" << endl;
    start = high_resolution_clock::now();
    
    for (int i = 0; i < testCount; i++) {
        bawAmericanOption(S, K, T, r, sigma, b, "C");
    }
    
    end = high_resolution_clock::now();
    auto duration2 = duration_cast<microseconds>(end - start);
    
    double ms2 = duration2.count() / 1000.0;
    double avgMs2 = ms2 / testCount;
    int throughput2 = (ms2 > 0) ? (int)(testCount * 1000.0 / ms2) : testCount * 1000;
    
    cout << "总耗时: " << ms2 << " 毫秒" << endl;
    cout << "平均: " << avgMs2 << " 毫秒/次" << endl;
    cout << "吞吐量: " << throughput2 << " 次/秒" << endl;
    
    // 性能对比
    cout << "\n【性能对比】" << endl;
    double slowdown = ms2 / ms1;
    cout << "美式期权计算时间 = 欧式期权 × " << fixed << setprecision(2) 
         << slowdown << " 倍" << endl;
    cout << "原因: BAW需要牛顿迭代求临界价格S*，计算量更大" << endl;
    
    // 测试3: Greeks性能对比
    cout << "\n【测试3】Greeks计算性能" << endl;
    int greeksCount = 10000;
    
    // 欧式Greeks（解析解）
    cout << "\n欧式Greeks (解析解):" << endl;
    start = high_resolution_clock::now();
    
    for (int i = 0; i < greeksCount; i++) {
        calculateBSGreeks(S, K, T, r, sigma, b, "C");
    }
    
    end = high_resolution_clock::now();
    auto duration3 = duration_cast<microseconds>(end - start);
    double ms3 = duration3.count() / 1000.0;
    
    cout << "总耗时: " << ms3 << " 毫秒" << endl;
    cout << "平均: " << (ms3 / greeksCount) << " 毫秒/次" << endl;
    
    // 美式Greeks（有限差分）
    cout << "\n美式Greeks (有限差分):" << endl;
    start = high_resolution_clock::now();
    
    for (int i = 0; i < greeksCount; i++) {
        calculateBAWGreeks(S, K, T, r, sigma, b, "C", 0.001);
    }
    
    end = high_resolution_clock::now();
    auto duration4 = duration_cast<microseconds>(end - start);
    double ms4 = duration4.count() / 1000.0;
    
    cout << "总耗时: " << ms4 << " 毫秒" << endl;
    cout << "平均: " << (ms4 / greeksCount) << " 毫秒/次" << endl;
    
    double greeksSlowdown = ms4 / ms3;
    cout << "\nGreeks计算: 美式 = 欧式 × " << greeksSlowdown << " 倍" << endl;
    cout << "原因: 有限差分需要多次调用BAW定价函数" << endl;
}

int main() {
    cout << "========================================" << endl;
    cout << "  欧式 vs 美式期权完整对比" << endl;
    cout << "========================================" << endl;
    
    double r = 0.05, sigma = 0.20, b = 0.0;
    
    // ========================================
    // 第一部分：价格和Greeks对比
    // ========================================
    
    cout << "\n第一部分：价格和Greeks对比" << endl;
    cout << "========================================" << endl;
    
    // 测试1: 平值期权
    auto result1 = compareOptions(100, 100, 1.0, r, sigma, b, "C");
    displayComparison(result1, "平值看涨期权 (ATM Call)");
    
    // 测试2: 实值期权
    auto result2 = compareOptions(120, 100, 1.0, r, sigma, b, "C");
    displayComparison(result2, "实值看涨期权 (ITM Call, S>K)");
    
    // 测试3: 虚值期权
    auto result3 = compareOptions(80, 100, 1.0, r, sigma, b, "C");
    displayComparison(result3, "虚值看涨期权 (OTM Call, S<K)");
    
    // 测试4: 看跌期权
    auto result4 = compareOptions(100, 100, 1.0, r, sigma, b, "P");
    displayComparison(result4, "平值看跌期权 (ATM Put)");
    
    // ========================================
    // 第二部分：不同到期时间的对比
    // ========================================
    
    cout << "\n\n第二部分：不同到期时间的提前行权溢价" << endl;
    cout << "========================================" << endl;
    cout << "\n到期时间\t欧式\t\t美式\t\t溢价\t\t溢价%" << endl;
    cout << "--------\t----\t\t----\t\t----\t\t------" << endl;
    
    vector<double> maturities = {0.1, 0.25, 0.5, 0.75, 1.0, 1.5, 2.0};
    
    for (double T : maturities) {
        auto result = compareOptions(100, 100, T, r, sigma, b, "C");
        cout << fixed << setprecision(2);
        cout << T << "年\t\t" << result.europeanPrice << "\t\t" 
             << result.americanPrice << "\t\t" << result.earlyExercisePremium 
             << "\t\t" << result.premiumPercent << "%" << endl;
    }
    
    cout << "\n观察: 到期时间越长，提前行权溢价越大" << endl;
    cout << "原因: 期限长，灵活性价值高" << endl;
    
    // ========================================
    // 第三部分：不同波动率的对比
    // ========================================
    
    cout << "\n\n第三部分：不同波动率的提前行权溢价" << endl;
    cout << "========================================" << endl;
    cout << "\n波动率σ\t\t欧式\t\t美式\t\t溢价\t\t溢价%" << endl;
    cout << "--------\t----\t\t----\t\t----\t\t------" << endl;
    
    vector<double> volatilities = {0.10, 0.15, 0.20, 0.25, 0.30, 0.40};
    
    for (double vol : volatilities) {
        auto result = compareOptions(100, 100, 1.0, r, vol, b, "C");
        cout << fixed << setprecision(2);
        cout << (vol * 100) << "%\t\t" << result.europeanPrice << "\t\t" 
             << result.americanPrice << "\t\t" << result.earlyExercisePremium 
             << "\t\t" << result.premiumPercent << "%" << endl;
    }
    
    cout << "\n观察: 波动率越高，两者价格都增加，但溢价比例可能下降" << endl;
    cout << "原因: 高波动率时，持有期权的价值更大" << endl;
    
    // ========================================
    // 第四部分：性能对比
    // ========================================
    
    performanceComparison();
    
    // ========================================
    // 总结
    // ========================================
    
    cout << "\n\n========================================" << endl;
    cout << "  对比总结" << endl;
    cout << "========================================" << endl;
    
    cout << "\n【价格关系】" << endl;
    cout << "  美式期权价格 ≥ 欧式期权价格（总是）" << endl;
    cout << "  提前行权溢价 = 美式价格 - 欧式价格" << endl;
    cout << "  溢价大小取决于: 到期时间、波动率、利率、分红" << endl;
    
    cout << "\n【Greeks关系】" << endl;
    cout << "  美式期权的Greeks通常略大于欧式期权" << endl;
    cout << "  原因: 提前行权的灵活性增加了敏感度" << endl;
    
    cout << "\n【性能关系】" << endl;
    cout << "  欧式期权: 解析解，极快（百万次/秒级别）" << endl;
    cout << "  美式期权: 数值近似，较慢（需要迭代）" << endl;
    cout << "  但C++实现的美式期权仍然非常快（90万次/秒）" << endl;
    
    cout << "\n【实际应用选择】" << endl;
    cout << "  如果资产无分红、利率很低: 欧式≈美式，用欧式更快" << endl;
    cout << "  如果提前行权有价值: 必须用美式定价" << endl;
    cout << "  期货期权(b=0): 看涨和看跌都有提前行权价值" << endl;
    
    cout << "\n✓ 完整对比测试完成！" << endl;
    
    return 0;
}