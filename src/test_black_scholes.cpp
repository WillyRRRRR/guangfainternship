/**
 * test_black_scholes.cpp
 * 测试欧式期权定价和Greeks计算
 */

#include <iostream>
#include <iomanip>
#include "black_scholes.h"

int main() {
    std::cout << std::fixed << std::setprecision(4);
    
    std::cout << "=== Black-Scholes欧式期权定价测试 ===" << std::endl;
    std::cout << "\n测试参数:" << std::endl;
    
    // 测试参数（与你的Python代码一致）
    double S = 100.0;      // 标的价格
    double K = 100.0;      // 行权价
    double T = 1.0;        // 1年到期
    double r = 0.05;       // 5%无风险利率
    double sigma = 0.20;   // 20%波动率
    double b = 0.0;        // 期货期权，b=0
    
    std::cout << "标的价格 S = " << S << std::endl;
    std::cout << "行权价 K   = " << K << std::endl;
    std::cout << "到期时间 T = " << T << " 年" << std::endl;
    std::cout << "利率 r     = " << r * 100 << "%" << std::endl;
    std::cout << "波动率 σ   = " << sigma * 100 << "%" << std::endl;
    std::cout << "b参数      = " << b << " (期货期权)" << std::endl;
    
    // 计算看涨期权
    std::cout << "\n--- 看涨期权 (Call) ---" << std::endl;
    double callPrice = blackScholes(S, K, T, r, sigma, b, "C");
    double callDelta = calculateDelta(S, K, T, r, sigma, b, "C");
    double callGamma = calculateGamma(S, K, T, r, sigma, b);
    double callVega = calculateVega(S, K, T, r, sigma, b);
    double callTheta = calculateTheta(S, K, T, r, sigma, b, "C");
    
    std::cout << "期权价格: " << callPrice << std::endl;
    std::cout << "Delta:    " << callDelta << std::endl;
    std::cout << "Gamma:    " << callGamma << std::endl;
    std::cout << "Vega:     " << callVega << std::endl;
    std::cout << "Theta:    " << callTheta << std::endl;
    
    // 计算看跌期权
    std::cout << "\n--- 看跌期权 (Put) ---" << std::endl;
    double putPrice = blackScholes(S, K, T, r, sigma, b, "P");
    double putDelta = calculateDelta(S, K, T, r, sigma, b, "P");
    double putTheta = calculateTheta(S, K, T, r, sigma, b, "P");
    
    std::cout << "期权价格: " << putPrice << std::endl;
    std::cout << "Delta:    " << putDelta << std::endl;
    std::cout << "Gamma:    " << callGamma << " (与Call相同)" << std::endl;
    std::cout << "Vega:     " << callVega << " (与Call相同)" << std::endl;
    std::cout << "Theta:    " << putTheta << std::endl;
    
    // Put-Call Parity验证
    std::cout << "\n--- Put-Call Parity验证 ---" << std::endl;
    double parity = callPrice - putPrice;
    double expected = S * std::exp((b - r) * T) - K * std::exp(-r * T);
    std::cout << "C - P = " << parity << std::endl;
    std::cout << "S*e^((b-r)T) - K*e^(-rT) = " << expected << std::endl;
    std::cout << "误差: " << std::abs(parity - expected) << std::endl;
    
    if (std::abs(parity - expected) < 0.0001) {
        std::cout << "✓ Put-Call Parity验证通过！" << std::endl;
    } else {
        std::cout << "✗ Put-Call Parity验证失败！" << std::endl;
    }
    
    std::cout << "\n=== 不同行权价的期权价格 ===" << std::endl;
    std::cout << "行权价K\t看涨价格\t看跌价格" << std::endl;
    std::cout << "-------\t--------\t--------" << std::endl;
    
    for (double k = 80.0; k <= 120.0; k += 10.0) {
        double c = blackScholes(S, k, T, r, sigma, b, "C");
        double p = blackScholes(S, k, T, r, sigma, b, "P");
        std::cout << k << "\t" << c << "\t" << p << std::endl;
    }
    
    std::cout << "\n✓ Black-Scholes测试完成！" << std::endl;
    std::cout << "\n下一步：实现BAW美式期权定价..." << std::endl;
    
    return 0;
}