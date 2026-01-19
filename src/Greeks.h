/**
 * greeks.h
 * 期权Greeks计算（风险指标）
 * 
 * Delta: 期权价格对标的价格的敏感度
 * Gamma: Delta的变化率
 * Vega: 期权价格对波动率的敏感度
 * Theta: 时间衰减
 * Rho: 对利率的敏感度
 */

#ifndef GREEKS_H
#define GREEKS_H

#include <cmath>
#include "baw.h"
#include "black_scholes.h"

/**
 * Greeks结构体 - 存储所有风险指标
 */
struct Greeks {
    double price;      // 期权价格
    double delta;      // Delta (∂V/∂S)
    double gamma;      // Gamma (∂²V/∂S²)
    double vega;       // Vega (∂V/∂σ)
    double theta;      // Theta (∂V/∂T)
    double rho;        // Rho (∂V/∂r)
};

/**
 * 用有限差分法计算BAW美式期权的Greeks
 * 
 * @param S 标的价格
 * @param K 行权价
 * @param T 到期时间
 * @param r 无风险利率
 * @param sigma 波动率
 * @param b cost of carry
 * @param optionType "C"或"P"
 * @param pct_change 扰动百分比（默认0.01，即1%）
 * @return Greeks结构体
 */
Greeks calculateBAWGreeks(double S, double K, double T, double r, 
                         double sigma, double b, const std::string& optionType,
                         double pct_change = 0.01) {
    
    Greeks greeks;
    
    // 基准价格
    greeks.price = bawAmericanOption(S, K, T, r, sigma, b, optionType);
    
    // Delta: (V(S+ΔS) - V(S-ΔS)) / (2*ΔS)
    double dS = S * pct_change;
    double V_up_S = bawAmericanOption(S + dS, K, T, r, sigma, b, optionType);
    double V_down_S = bawAmericanOption(S - dS, K, T, r, sigma, b, optionType);
    greeks.delta = (V_up_S - V_down_S) / (2.0 * dS);
    
    // Gamma: (V(S+ΔS) + V(S-ΔS) - 2*V(S)) / (ΔS)²
    greeks.gamma = (V_up_S + V_down_S - 2.0 * greeks.price) / (dS * dS);
    
    // Vega: (V(σ+Δσ) - V(σ-Δσ)) / (2*Δσ)
    double d_sigma = sigma * pct_change;
    double V_up_sigma = bawAmericanOption(S, K, T, r, sigma + d_sigma, b, optionType);
    double V_down_sigma = bawAmericanOption(S, K, T, r, sigma - d_sigma, b, optionType);
    greeks.vega = (V_up_sigma - V_down_sigma) / (2.0 * d_sigma);
    
    // Theta: (V(T-ΔT) - V(T+ΔT)) / (2*ΔT)
    // 注意：Theta是负的（时间流逝，期权价值减少）
    double dT = T * pct_change;
    if (T - dT > 0.001 && T + dT < 10.0) {  // 确保T在合理范围
        double V_down_T = bawAmericanOption(S, K, T - dT, r, sigma, b, optionType);
        double V_up_T = bawAmericanOption(S, K, T + dT, r, sigma, b, optionType);
        greeks.theta = (V_down_T - V_up_T) / (2.0 * dT);
    } else {
        greeks.theta = 0.0;
    }
    
    // Rho: (V(r+Δr) - V(r-Δr)) / (2*Δr)
    double dr = std::max(r * pct_change, 0.0001);  // 至少扰动0.01%
    double db = (b == 0.0) ? 0.0 : dr;  // 如果b=0（期货），不变；否则随r变化
    
    double V_up_r = bawAmericanOption(S, K, T, r + dr, sigma, b + db, optionType);
    double V_down_r = bawAmericanOption(S, K, T, r - dr, sigma, b - db, optionType);
    greeks.rho = (V_up_r - V_down_r) / (2.0 * dr);
    
    return greeks;
}

/**
 * 计算欧式期权的Greeks（解析解，更快更精确）
 */
Greeks calculateBSGreeks(double S, double K, double T, double r, 
                        double sigma, double b, const std::string& optionType) {
    
    Greeks greeks;
    
    // 基准价格
    greeks.price = blackScholes(S, K, T, r, sigma, b, optionType);
    
    // 计算d1和d2
    double d1 = (std::log(S / K) + (b + 0.5 * sigma * sigma) * T) / (sigma * std::sqrt(T));
    double d2 = d1 - sigma * std::sqrt(T);
    
    // Delta（解析解）
    if (optionType == "C" || optionType == "c") {
        greeks.delta = std::exp((b - r) * T) * normalCDF(d1);
    } else {
        greeks.delta = std::exp((b - r) * T) * (normalCDF(d1) - 1.0);
    }
    
    // Gamma（解析解，Call和Put相同）
    greeks.gamma = normalPDF(d1) * std::exp((b - r) * T) / (S * sigma * std::sqrt(T));
    
    // Vega（解析解，Call和Put相同）
    greeks.vega = S * std::exp((b - r) * T) * normalPDF(d1) * std::sqrt(T);
    
    // Theta（解析解）
    double term1 = -S * std::exp((b - r) * T) * normalPDF(d1) * sigma / (2.0 * std::sqrt(T));
    
    if (optionType == "C" || optionType == "c") {
        double term2 = -(b - r) * S * std::exp((b - r) * T) * normalCDF(d1);
        double term3 = -r * K * std::exp(-r * T) * normalCDF(d2);
        greeks.theta = term1 + term2 + term3;
    } else {
        double term2 = -(b - r) * S * std::exp((b - r) * T) * normalCDF(-d1);
        double term3 = r * K * std::exp(-r * T) * normalCDF(-d2);
        greeks.theta = term1 + term2 + term3;
    }
    
    // Rho（解析解）
    if (optionType == "C" || optionType == "c") {
        greeks.rho = K * T * std::exp(-r * T) * normalCDF(d2);
    } else {
        greeks.rho = -K * T * std::exp(-r * T) * normalCDF(-d2);
    }
    
    return greeks;
}

/**
 * 打印Greeks（格式化输出）
 */
void printGreeks(const Greeks& greeks, const std::string& label = "") {
    if (!label.empty()) {
        std::cout << "=== " << label << " ===" << std::endl;
    }
    std::cout << std::fixed << std::setprecision(4);
    std::cout << "期权价格: " << greeks.price << std::endl;
    std::cout << "Delta:    " << greeks.delta << "  (价格对标的的敏感度)" << std::endl;
    std::cout << "Gamma:    " << greeks.gamma << "  (Delta的变化率)" << std::endl;
    std::cout << "Vega:     " << greeks.vega << "  (对波动率的敏感度)" << std::endl;
    std::cout << "Theta:    " << greeks.theta << "  (时间衰减，每天)" << std::endl;
    std::cout << "Rho:      " << greeks.rho << "  (对利率的敏感度)" << std::endl;
}

#endif // GREEKS_H