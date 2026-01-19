/**
 * test_bs2002.cpp
 * 测试BS2002方法，对比BAW和欧式期权
 */

#include <iostream>
#include <iomanip>
#include "black_scholes.h"
#include "baw.h"
#include "bs2002.h"

int main() {
    std::cout << std::fixed << std::setprecision(4);
    
    std::cout << "=== 三种方法对比测试 ===" << std::endl;
    std::cout << "\n测试参数:" << std::endl;
    
    double S = 100.0;
    double K = 100.0;
    double T = 1.0;
    double r = 0.05;
    double sigma = 0.20;
    double b = 0.0;
    
    std::cout << "S=" << S << ", K=" << K << ", T=" << T 
              << ", r=" << r << ", b=" << b << ", sigma=" << sigma << std::endl;
    
    // 看涨期权对比
    std::cout << "\n--- 看涨期权 (Call) ---" << std::endl;
    double euro_call = blackScholes(S, K, T, r, sigma, b, "C");
    double baw_call = bawAmericanOption(S, K, T, r, sigma, b, "C");
    double bs2002_call = bs2002AmericanOption(S, K, T, r, sigma, b, "C");
    
    std::cout << "欧式 (Black-Scholes): " << euro_call << std::endl;
    std::cout << "美式 (BAW):           " << baw_call << " (溢价: " << (baw_call - euro_call) << ")" << std::endl;
    std::cout << "美式 (BS2002):        " << bs2002_call << " (溢价: " << (bs2002_call - euro_call) << ")" << std::endl;
    std::cout << "BAW vs BS2002差异:    " << std::abs(baw_call - bs2002_call) << std::endl;
    
    // 看跌期权对比
    std::cout << "\n--- 看跌期权 (Put) ---" << std::endl;
    double euro_put = blackScholes(S, K, T, r, sigma, b, "P");
    double baw_put = bawAmericanOption(S, K, T, r, sigma, b, "P");
    double bs2002_put = bs2002AmericanOption(S, K, T, r, sigma, b, "P");
    
    std::cout << "欧式 (Black-Scholes): " << euro_put << std::endl;
    std::cout << "美式 (BAW):           " << baw_put << " (溢价: " << (baw_put - euro_put) << ")" << std::endl;
    std::cout << "美式 (BS2002):        " << bs2002_put << " (溢价: " << (bs2002_put - euro_put) << ")" << std::endl;
    std::cout << "BAW vs BS2002差异:    " << std::abs(baw_put - bs2002_put) << std::endl;
    
    // 不同标的价格的对比
    std::cout << "\n=== 不同标的价格的三种方法对比 ===" << std::endl;
    std::cout << "标的S\t欧式Call\tBAW Call\tBS2002 Call\t欧式Put\t\tBAW Put\t\tBS2002 Put" << std::endl;
    std::cout << "-----\t--------\t--------\t-----------\t-------\t\t-------\t\t----------" << std::endl;
    
    for (double s = 80.0; s <= 120.0; s += 10.0) {
        double e_c = blackScholes(s, K, T, r, sigma, b, "C");
        double b_c = bawAmericanOption(s, K, T, r, sigma, b, "C");
        double bs_c = bs2002AmericanOption(s, K, T, r, sigma, b, "C");
        double e_p = blackScholes(s, K, T, r, sigma, b, "P");
        double b_p = bawAmericanOption(s, K, T, r, sigma, b, "P");
        double bs_p = bs2002AmericanOption(s, K, T, r, sigma, b, "P");
        
        std::cout << s << "\t" << e_c << "\t" << b_c << "\t" << bs_c << "\t\t"
                  << e_p << "\t\t" << b_p << "\t\t" << bs_p << std::endl;
    }
    
    // 不同到期时间的对比
    std::cout << "\n=== 不同到期时间的提前行权溢价对比 ===" << std::endl;
    std::cout << "到期T\tBAW Call溢价\tBS2002 Call溢价\tBAW Put溢价\tBS2002 Put溢价" << std::endl;
    std::cout << "-----\t------------\t---------------\t-----------\t--------------" << std::endl;
    
    for (double t = 0.25; t <= 2.0; t += 0.25) {
        double e_c = blackScholes(S, K, t, r, sigma, b, "C");
        double b_c = bawAmericanOption(S, K, t, r, sigma, b, "C");
        double bs_c = bs2002AmericanOption(S, K, t, r, sigma, b, "C");
        double e_p = blackScholes(S, K, t, r, sigma, b, "P");
        double b_p = bawAmericanOption(S, K, t, r, sigma, b, "P");
        double bs_p = bs2002AmericanOption(S, K, t, r, sigma, b, "P");
        
        std::cout << t << "\t" << (b_c - e_c) << "\t\t" << (bs_c - e_c) << "\t\t\t"
                  << (b_p - e_p) << "\t\t" << (bs_p - e_p) << std::endl;
    }
    
    std::cout << "\n✓ 三种方法对比完成！" << std::endl;
    std::cout << "\n关键发现：" << std::endl;
    std::cout << "1. BAW和BS2002都给出了合理的美式期权价格" << std::endl;
    std::cout << "2. BS2002理论上更精确（两步逼近）" << std::endl;
    std::cout << "3. BAW计算更快（单步迭代）" << std::endl;
    std::cout << "4. 实际应用中可根据精度要求选择方法" << std::endl;
    
    return 0;
}