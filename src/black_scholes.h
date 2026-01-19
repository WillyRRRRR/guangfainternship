/**
 * black_scholes.h
 * Black-Scholes-Merton欧式期权定价
 * 
 * 这是美式期权定价的基础，也是对比参照
 */

#ifndef BLACK_SCHOLES_H
#define BLACK_SCHOLES_H

#include <cmath>
#include <string>

// 正态分布函数
inline double normalCDF(double x) {
    return 0.5 * std::erfc(-x / std::sqrt(2.0));
}

inline double normalPDF(double x) {
    static const double INV_SQRT_2PI = 0.3989422804014327;
    return INV_SQRT_2PI * std::exp(-0.5 * x * x);
}

/**
 * Black-Scholes-Merton欧式期权定价
 * 
 * @param S 标的价格（期货价格）
 * @param K 行权价
 * @param T 到期时间（年）
 * @param r 无风险利率
 * @param sigma 波动率
 * @param b cost of carry参数（期货期权b=0）
 * @param optionType "C"看涨期权, "P"看跌期权
 * @return 期权价格
 */
double blackScholes(double S, double K, double T, double r, 
                    double sigma, double b, const std::string& optionType) {
    
    // 计算d1和d2
    double d1 = (std::log(S / K) + (b + 0.5 * sigma * sigma) * T) / (sigma * std::sqrt(T));
    double d2 = d1 - sigma * std::sqrt(T);
    
    if (optionType == "C" || optionType == "c") {
        // 看涨期权
        double callPrice = S * std::exp((b - r) * T) * normalCDF(d1) 
                         - K * std::exp(-r * T) * normalCDF(d2);
        return callPrice;
    } else {
        // 看跌期权
        double putPrice = K * std::exp(-r * T) * normalCDF(-d2) 
                        - S * std::exp((b - r) * T) * normalCDF(-d1);
        return putPrice;
    }
}

/**
 * 计算Greeks - Delta
 * Delta = ∂V/∂S，衡量期权价格对标的价格变化的敏感度
 */
double calculateDelta(double S, double K, double T, double r, 
                      double sigma, double b, const std::string& optionType) {
    double d1 = (std::log(S / K) + (b + 0.5 * sigma * sigma) * T) / (sigma * std::sqrt(T));
    
    if (optionType == "C" || optionType == "c") {
        return std::exp((b - r) * T) * normalCDF(d1);
    } else {
        return std::exp((b - r) * T) * (normalCDF(d1) - 1.0);
    }
}

/**
 * 计算Greeks - Gamma
 * Gamma = ∂²V/∂S²，衡量Delta的变化率
 */
double calculateGamma(double S, double K, double T, double r, 
                      double sigma, double b) {
    double d1 = (std::log(S / K) + (b + 0.5 * sigma * sigma) * T) / (sigma * std::sqrt(T));
    return normalPDF(d1) * std::exp((b - r) * T) / (S * sigma * std::sqrt(T));
}

/**
 * 计算Greeks - Vega
 * Vega = ∂V/∂σ，衡量期权价格对波动率变化的敏感度
 */
double calculateVega(double S, double K, double T, double r, 
                     double sigma, double b) {
    double d1 = (std::log(S / K) + (b + 0.5 * sigma * sigma) * T) / (sigma * std::sqrt(T));
    return S * std::exp((b - r) * T) * normalPDF(d1) * std::sqrt(T);
}

/**
 * 计算Greeks - Theta
 * Theta = ∂V/∂T，衡量时间衰减
 */
double calculateTheta(double S, double K, double T, double r, 
                      double sigma, double b, const std::string& optionType) {
    double d1 = (std::log(S / K) + (b + 0.5 * sigma * sigma) * T) / (sigma * std::sqrt(T));
    double d2 = d1 - sigma * std::sqrt(T);
    
    double term1 = -S * std::exp((b - r) * T) * normalPDF(d1) * sigma / (2.0 * std::sqrt(T));
    
    if (optionType == "C" || optionType == "c") {
        double term2 = -(b - r) * S * std::exp((b - r) * T) * normalCDF(d1);
        double term3 = -r * K * std::exp(-r * T) * normalCDF(d2);
        return term1 + term2 + term3;
    } else {
        double term2 = -(b - r) * S * std::exp((b - r) * T) * normalCDF(-d1);
        double term3 = r * K * std::exp(-r * T) * normalCDF(-d2);
        return term1 + term2 + term3;
    }
}

#endif // BLACK_SCHOLES_H