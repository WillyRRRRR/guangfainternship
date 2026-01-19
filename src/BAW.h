/**
 * baw.h
 * BAW (Barone-Adesi and Whaley) 美式期权定价
 * 
 * 基于你的Python代码转换而来
 * BAW方法将美式期权分解为：欧式期权价值 + 提前行权溢价
 */

#ifndef BAW_H
#define BAW_H

#include <cmath>
#include <algorithm>
#include <stdexcept>
#include "black_scholes.h"

/**
 * 牛顿迭代法求解临界价格S*
 * 这是BAW方法的核心：找到最优提前行权的边界
 * 
 * @param K 行权价
 * @param T 到期时间
 * @param r 无风险利率
 * @param b cost of carry
 * @param sigma 波动率
 * @param optionType "C"或"P"
 * @return 临界价格S*
 */
double findCriticalPrice(double K, double T, double r, double b, 
                        double sigma, const std::string& optionType) {
    
    // 计算参数（完全按照Python代码）
    double M = 2.0 * r / (sigma * sigma);
    double N = 2.0 * b / (sigma * sigma);
    double k = 1.0 - std::exp(-r * T);  // 注意这里是小写k
    double q_inf, S_inf, h, S_seed;
    
    if (optionType == "C" || optionType == "c") {
        // 看涨期权
        // q2 = (-(N-1) + sqrt((N-1)**2 + 4*M/K))/2  # Python中的K是小写k
        q_inf = (-(N - 1.0) + std::sqrt((N - 1.0) * (N - 1.0) + 4.0 * M / k)) / 2.0;
        
        // S_infinite = X / (1-2*(-(N-1) + sqrt((N-1)**2 + 4*M))**-1)
        double temp = -(N - 1.0) + std::sqrt((N - 1.0) * (N - 1.0) + 4.0 * M);
        S_inf = K / (1.0 - 2.0 / temp);
        
        // 初始猜测值
        h = -(b * T + 2.0 * sigma * std::sqrt(T)) * K / (S_inf - K);
        S_seed = K + (S_inf - K) * (1.0 - std::exp(h));
        
    } else {
        // 看跌期权
        // q1 = (-(N-1) - sqrt((N-1)**2 + 4*M/K))/2
        q_inf = (-(N - 1.0) - std::sqrt((N - 1.0) * (N - 1.0) + 4.0 * M / k)) / 2.0;
        
        // S_infinite = X / (1-2*(-(N-1) - sqrt((N-1)**2 + 4*M))**-1)
        double temp = -(N - 1.0) - std::sqrt((N - 1.0) * (N - 1.0) + 4.0 * M);
        S_inf = K / (1.0 - 2.0 / temp);
        
        // 初始猜测值
        h = (b * T - 2.0 * sigma * std::sqrt(T)) * K / (K - S_inf);
        S_seed = S_inf + (K - S_inf) * std::exp(h);
    }
    
    // 牛顿迭代求解（完全按照Python的逻辑）
    double S_crit = S_seed;
    const int MAX_ITER = 100;
    const double TOL = 1e-5;  // 与Python一致
    
    for (int i = 0; i < MAX_ITER; i++) {
        // 计算d1
        double d1 = (std::log(S_crit / K) + (b + 0.5 * sigma * sigma) * T) 
                   / (sigma * std::sqrt(T));
        
        // 计算欧式期权价格
        double bs_price = blackScholes(S_crit, K, T, r, sigma, b, optionType);
        
        double q, LHS, RHS, bi;
        
        if (optionType == "C" || optionType == "c") {
            // 看涨期权
            q = (-(N - 1.0) + std::sqrt((N - 1.0) * (N - 1.0) + 4.0 * M / k)) / 2.0;
            
            // LHS = S - K
            LHS = S_crit - K;
            
            // RHS = BS + (1 - exp((b-r)*T) * N(d1)) * S / q
            RHS = bs_price + (1.0 - std::exp((b - r) * T) * normalCDF(d1)) * S_crit / q;
            
            // bi: 迭代斜率
            bi = std::exp((b - r) * T) * normalCDF(d1) * (1.0 - 1.0 / q) 
               + (1.0 - std::exp((b - r) * T) * normalPDF(d1) / (sigma * std::sqrt(T))) / q;
            
            // 检查收敛
            if (std::abs((LHS - RHS) / K) < TOL) {
                return S_crit;
            }
            
            // 更新S
            S_crit = (K + RHS - bi * S_crit) / (1.0 - bi);
            
            // 边界保护
            if (S_crit <= K) S_crit = K * 1.001;
            
        } else {
            // 看跌期权
            q = (-(N - 1.0) - std::sqrt((N - 1.0) * (N - 1.0) + 4.0 * M / k)) / 2.0;
            
            // LHS = K - S
            LHS = K - S_crit;
            
            // RHS = BS - (1 - exp((b-r)*T) * N(-d1)) * S / q
            RHS = bs_price - (1.0 - std::exp((b - r) * T) * normalCDF(-d1)) * S_crit / q;
            
            // bi: 迭代斜率
            bi = -std::exp((b - r) * T) * normalCDF(-d1) * (1.0 - 1.0 / q) 
               - (1.0 + std::exp((b - r) * T) * normalPDF(-d1) / (sigma * std::sqrt(T))) / q;
            
            // 检查收敛
            if (std::abs((LHS - RHS) / K) < TOL) {
                return S_crit;
            }
            
            // 更新S
            S_crit = (K - RHS + bi * S_crit) / (1.0 + bi);
            
            // 边界保护
            if (S_crit >= K) S_crit = K * 0.999;
        }
    }
    
    // 如果没有收敛，返回NaN
    return std::numeric_limits<double>::quiet_NaN();
}

/**
 * BAW美式期权定价
 * 
 * @param S 标的价格
 * @param K 行权价
 * @param T 到期时间
 * @param r 无风险利率
 * @param sigma 波动率
 * @param b cost of carry
 * @param optionType "C"或"P"
 * @return 美式期权价格
 */
double bawAmericanOption(double S, double K, double T, double r, 
                        double sigma, double b, const std::string& optionType) {
    
    // 特殊情况：如果b >= r，美式看涨期权 = 欧式看涨期权
    if ((optionType == "C" || optionType == "c") && b >= r) {
        return blackScholes(S, K, T, r, sigma, b, optionType);
    }
    
    // 计算欧式期权价格
    double european_price = blackScholes(S, K, T, r, sigma, b, optionType);
    
    // 临界价格
    double S_crit = findCriticalPrice(K, T, r, b, sigma, optionType);
    
    // 如果S_crit是NaN，返回NaN
    if (std::isnan(S_crit)) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    
    // 计算参数
    double M = 2.0 * r / (sigma * sigma);
    double N = 2.0 * b / (sigma * sigma);
    double k = 1.0 - std::exp(-r * T);
    
    double q, A, american_price;
    
    if (optionType == "C" || optionType == "c") {
        // 看涨期权
        q = (-(N - 1.0) + std::sqrt((N - 1.0) * (N - 1.0) + 4.0 * M / k)) / 2.0;
        
        // 如果当前价格 >= 临界价格，立刻行权
        if (S >= S_crit) {
            return S - K;
        }
        
        // 计算提前行权溢价系数A
        double d1 = (std::log(S_crit / K) + (b + 0.5 * sigma * sigma) * T) 
                   / (sigma * std::sqrt(T));
        A = (S_crit / q) * (1.0 - std::exp((b - r) * T) * normalCDF(d1));
        
        // 美式期权 = 欧式期权 + 提前行权溢价
        american_price = european_price + A * std::pow(S / S_crit, q);
        
    } else {
        // 看跌期权
        q = (-(N - 1.0) - std::sqrt((N - 1.0) * (N - 1.0) + 4.0 * M / k)) / 2.0;
        
        // 如果当前价格 <= 临界价格，立刻行权
        if (S <= S_crit) {
            return K - S;
        }
        
        // 计算提前行权溢价系数A
        double d1 = (std::log(S_crit / K) + (b + 0.5 * sigma * sigma) * T) 
                   / (sigma * std::sqrt(T));
        A = -(S_crit / q) * (1.0 - std::exp((b - r) * T) * normalCDF(-d1));
        
        // 美式期权 = 欧式期权 + 提前行权溢价
        american_price = european_price + A * std::pow(S / S_crit, q);
    }
    
    return american_price;
}

#endif // BAW_H