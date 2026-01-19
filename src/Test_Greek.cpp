/**
 * test_greeks.cpp
 * 测试Greeks计算
 */

#include <iostream>
#include <iomanip>
#include "greeks.h"

int main() {
    std::cout << "=== 期权Greeks风险指标测试 ===" << std::endl;
    
    // 测试参数
    double S = 100.0;
    double K = 100.0;
    double T = 1.0;
    double r = 0.05;
    double sigma = 0.20;
    double b = 0.0;
    
    std::cout << "\n测试参数: S=" << S << ", K=" << K << ", T=" << T 
              << ", r=" << r << ", sigma=" << sigma << ", b=" << b << std::endl;
    
    // 欧式期权Greeks（解析解）
    std::cout << "\n--- 欧式看涨期权Greeks（解析解） ---" << std::endl;
    Greeks bs_call = calculateBSGreeks(S, K, T, r, sigma, b, "C");
    printGreeks(bs_call);
    
    std::cout << "\n--- 欧式看跌期权Greeks（解析解） ---" << std::endl;
    Greeks bs_put = calculateBSGreeks(S, K, T, r, sigma, b, "P");
    printGreeks(bs_put);
    
    // 美式期权Greeks（数值解）
    std::cout << "\n--- 美式看涨期权Greeks（BAW+有限差分） ---" << std::endl;
    Greeks baw_call = calculateBAWGreeks(S, K, T, r, sigma, b, "C");
    printGreeks(baw_call);
    
    std::cout << "\n--- 美式看跌期权Greeks（BAW+有限差分） ---" << std::endl;
    Greeks baw_put = calculateBAWGreeks(S, K, T, r, sigma, b, "P");
    printGreeks(baw_put);
    
    // 对比欧式和美式的Greeks差异
    std::cout << "\n=== 欧式vs美式Greeks对比（看涨期权） ===" << std::endl;
    std::cout << std::fixed << std::setprecision(4);
    std::cout << "指标\t\t欧式\t\t美式\t\t差异" << std::endl;
    std::cout << "----\t\t----\t\t----\t\t----" << std::endl;
    std::cout << "价格\t\t" << bs_call.price << "\t\t" << baw_call.price 
              << "\t\t" << (baw_call.price - bs_call.price) << std::endl;
    std::cout << "Delta\t\t" << bs_call.delta << "\t\t" << baw_call.delta 
              << "\t\t" << (baw_call.delta - bs_call.delta) << std::endl;
    std::cout << "Gamma\t\t" << bs_call.gamma << "\t\t" << baw_call.gamma 
              << "\t\t" << (baw_call.gamma - bs_call.gamma) << std::endl;
    std::cout << "Vega\t\t" << bs_call.vega << "\t\t" << baw_call.vega 
              << "\t\t" << (baw_call.vega - bs_call.vega) << std::endl;
    std::cout << "Theta\t\t" << bs_call.theta << "\t\t" << baw_call.theta 
              << "\t\t" << (baw_call.theta - bs_call.theta) << std::endl;
    
    // 不同标的价格的Greeks变化
    std::cout << "\n=== 不同标的价格的Delta变化（美式看涨） ===" << std::endl;
    std::cout << "标的价格\t期权价格\tDelta\t\tGamma" << std::endl;
    std::cout << "--------\t--------\t-----\t\t-----" << std::endl;
    
    for (double s = 80.0; s <= 120.0; s += 5.0) {
        Greeks g = calculateBAWGreeks(s, K, T, r, sigma, b, "C", 0.001);  // 更小的扰动
        std::cout << s << "\t\t" << g.price << "\t\t" << g.delta 
                  << "\t\t" << g.gamma << std::endl;
    }
    
    // 不同波动率的Vega变化
    std::cout << "\n=== 不同波动率的Vega变化（美式看涨） ===" << std::endl;
    std::cout << "波动率σ\t\t期权价格\tVega" << std::endl;
    std::cout << "--------\t--------\t----" << std::endl;
    
    for (double sig = 0.10; sig <= 0.40; sig += 0.05) {
        Greeks g = calculateBAWGreeks(S, K, T, r, sig, b, "C", 0.001);
        std::cout << sig << "\t\t" << g.price << "\t\t" << g.vega << std::endl;
    }
    
    // 不同到期时间的Theta变化
    std::cout << "\n=== 不同到期时间的Theta变化（美式看涨） ===" << std::endl;
    std::cout << "到期时间T\t期权价格\tTheta(年)\tTheta(天)" << std::endl;
    std::cout << "---------\t--------\t---------\t---------" << std::endl;
    
    for (double t = 0.25; t <= 2.0; t += 0.25) {
        Greeks g = calculateBAWGreeks(S, K, t, r, sigma, b, "C", 0.001);
        std::cout << t << "\t\t" << g.price << "\t\t" << g.theta 
                  << "\t\t" << (g.theta / 365.0) << std::endl;
    }
    
    std::cout << "\n✓ Greeks计算测试完成！" << std::endl;
    std::cout << "\n风险管理应用：" << std::endl;
    std::cout << "- Delta对冲：持有期权需要对冲 Delta * 持仓数量 的标的" << std::endl;
    std::cout << "- Gamma风险：Gamma大表示Delta变化快，需要频繁调整对冲" << std::endl;
    std::cout << "- Vega风险：波动率变化1%，期权价格变化 Vega" << std::endl;
    std::cout << "- Theta衰减：每天期权价值损失 Theta/365" << std::endl;
    
    return 0;
}