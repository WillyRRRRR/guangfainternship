/**
 * test_baw.cpp
 * 测试BAW美式期权定价，对比欧式期权
 */

#include <iostream>
#include <iomanip>
#include "black_scholes.h"
#include "baw.h"

int main() {
    std::cout << std::fixed << std::setprecision(4);
    
    std::cout << "=== BAW美式期权定价测试 ===" << std::endl;
    std::cout << "\n测试参数:" << std::endl;
    
    // 标准测试参数
    double S = 100.0;
    double K = 100.0;
    double T = 1.0;
    double r = 0.05;
    double sigma = 0.20;
    double b = 0.0;  // 期货期权
    
    std::cout << "标的价格 S = " << S << std::endl;
    std::cout << "行权价 K   = " << K << std::endl;
    std::cout << "到期时间 T = " << T << " 年" << std::endl;
    std::cout << "利率 r     = " << r * 100 << "%" << std::endl;
    std::cout << "波动率 σ   = " << sigma * 100 << "%" << std::endl;
    std::cout << "b参数      = " << b << " (期货期权)" << std::endl;
    
    // 看涨期权对比
    std::cout << "\n--- 看涨期权 (Call) ---" << std::endl;
    double call_european = blackScholes(S, K, T, r, sigma, b, "C");
    double call_american = bawAmericanOption(S, K, T, r, sigma, b, "C");
    double call_premium = call_american - call_european;
    
    std::cout << "欧式期权价格: " << call_european << std::endl;
    std::cout << "美式期权价格: " << call_american << std::endl;
    std::cout << "提前行权溢价: " << call_premium << std::endl;
    std::cout << "溢价率:       " << (call_premium / call_european * 100) << "%" << std::endl;
    
    // 看跌期权对比
    std::cout << "\n--- 看跌期权 (Put) ---" << std::endl;
    double put_european = blackScholes(S, K, T, r, sigma, b, "P");
    double put_american = bawAmericanOption(S, K, T, r, sigma, b, "P");
    double put_premium = put_american - put_european;
    
    std::cout << "欧式期权价格: " << put_european << std::endl;
    std::cout << "美式期权价格: " << put_american << std::endl;
    std::cout << "提前行权溢价: " << put_premium << std::endl;
    std::cout << "溢价率:       " << (put_premium / put_european * 100) << "%" << std::endl;
    
    // 不同标的价格下的期权价格
    std::cout << "\n=== 不同标的价格的美式期权价格 ===" << std::endl;
    std::cout << "标的价格\t欧式Call\t美式Call\t溢价\t\t欧式Put\t\t美式Put\t\t溢价" << std::endl;
    std::cout << "--------\t--------\t--------\t----\t\t-------\t\t-------\t\t----" << std::endl;
    
    for (double s = 80.0; s <= 120.0; s += 5.0) {
        double euro_c = blackScholes(s, K, T, r, sigma, b, "C");
        double amer_c = bawAmericanOption(s, K, T, r, sigma, b, "C");
        double euro_p = blackScholes(s, K, T, r, sigma, b, "P");
        double amer_p = bawAmericanOption(s, K, T, r, sigma, b, "P");
        
        std::cout << s << "\t\t" 
                  << euro_c << "\t\t" << amer_c << "\t\t" << (amer_c - euro_c) << "\t\t"
                  << euro_p << "\t\t" << amer_p << "\t\t" << (amer_p - euro_p) << std::endl;
    }
    
    // 临界价格测试
    std::cout << "\n=== 临界价格S*测试 ===" << std::endl;
    double S_crit_call = findCriticalPrice(K, T, r, b, sigma, "C");
    double S_crit_put = findCriticalPrice(K, T, r, b, sigma, "P");
    
    std::cout << "看涨期权临界价格 S*: " << S_crit_call << std::endl;
    std::cout << "  含义：当标的价格 >= " << S_crit_call << " 时，立刻行权最优" << std::endl;
    std::cout << "\n看跌期权临界价格 S*: " << S_crit_put << std::endl;
    std::cout << "  含义：当标的价格 <= " << S_crit_put << " 时，立刻行权最优" << std::endl;
    
    // 不同到期时间的溢价
    std::cout << "\n=== 不同到期时间的提前行权溢价 ===" << std::endl;
    std::cout << "到期时间(年)\t看涨溢价\t看跌溢价" << std::endl;
    std::cout << "------------\t--------\t--------" << std::endl;
    
    for (double t = 0.25; t <= 2.0; t += 0.25) {
        double c_euro = blackScholes(S, K, t, r, sigma, b, "C");
        double c_amer = bawAmericanOption(S, K, t, r, sigma, b, "C");
        double p_euro = blackScholes(S, K, t, r, sigma, b, "P");
        double p_amer = bawAmericanOption(S, K, t, r, sigma, b, "P");
        
        std::cout << t << "\t\t\t" 
                  << (c_amer - c_euro) << "\t\t" 
                  << (p_amer - p_euro) << std::endl;
    }
    
    std::cout << "\n✓ BAW美式期权定价测试完成！" << std::endl;
    std::cout << "\n关键发现：" << std::endl;
    std::cout << "1. 美式期权价格 >= 欧式期权价格（提前行权权利有价值）" << std::endl;
    std::cout << "2. 对于期货期权(b=0<r)，看涨和看跌都可能提前行权" << std::endl;
    std::cout << "3. 越深度实值的期权，提前行权溢价越大" << std::endl;
    std::cout << "4. 时间越长，提前行权的灵活性价值越大" << std::endl;
    
    std::cout << "\n下一步：性能测试（C++ vs Python）..." << std::endl;
    
    return 0;
}