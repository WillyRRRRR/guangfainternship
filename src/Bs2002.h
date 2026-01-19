/**
 * bs2002.h
 * Bjerksund-Stensland 2002美式期权定价
 * 
 * 两步逼近法，比BAW更精确
 * 基于你的Python代码转换而来
 */

#ifndef BS2002_H
#define BS2002_H

#include <cmath>
#include <algorithm>
#include "black_scholes.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/**
 * 标准二元正态分布累积函数
 * M(a, b, rho) = P(X <= a, Y <= b) where (X,Y) ~ N(0,0,1,1,rho)
 * 使用Drezner-Wesolowsky (1990) 算法
 */
double bivariateCDF(double h, double k, double rho) {
    // 特殊情况处理
    if (std::abs(rho) >= 1.0) {
        if (rho >= 1.0) {
            return normalCDF(std::min(h, k));
        } else {
            return std::max(0.0, normalCDF(h) - normalCDF(-k));
        }
    }
    
    // Drezner-Wesolowsky算法的权重和节点
    const int n = 10;
    const double w[10] = {0.24840615, 0.39233107, 0.21141819, 0.03324666, 
                          0.00082485, 0.24840615, 0.39233107, 0.21141819, 
                          0.03324666, 0.00082485};
    const double x[10] = {-0.98156063, -0.90411725, -0.76990267, -0.58731795, 
                          -0.36783149, 0.98156063, 0.90411725, 0.76990267, 
                          0.58731795, 0.36783149};
    
    double bvn = 0.0;
    double h1 = h;
    double k1 = k;
    double rho1 = rho;
    
    // 算法主体
    if (std::abs(rho1) < 0.3) {
        // 低相关性情况
        double hs = (h1 * h1 + k1 * k1) / 2.0;
        double asr = std::asin(rho1);
        
        for (int i = 0; i < n; i++) {
            double sn = std::sin(asr * (1.0 + x[i]) / 2.0);
            bvn += w[i] * std::exp((sn * h1 * k1 - hs) / (1.0 - sn * sn));
        }
        bvn = bvn * asr / (4.0 * M_PI) + normalCDF(h1) * normalCDF(k1);
    } else {
        // 高相关性情况
        if (rho1 < 0.0) {
            k1 = -k1;
            rho1 = -rho1;
        }
        
        if (std::abs(rho1) < 1.0) {
            double as = (1.0 - rho1) * (1.0 + rho1);
            double a = std::sqrt(as);
            double bs = (h1 - k1) * (h1 - k1);
            double c = (4.0 - h1 * k1) / 8.0;
            double d = (12.0 - h1 * k1) / 16.0;
            double asr = -(bs / as + h1 * k1) / 2.0;
            
            if (asr > -100.0) {
                bvn = a * std::exp(asr) * (1.0 - c * (bs - as) * (1.0 - d * bs / 5.0) / 3.0 
                      + c * d * as * as / 5.0);
            }
            
            if (-h1 * k1 < 100.0) {
                double b = std::sqrt(bs);
                bvn -= std::exp(-h1 * k1 / 2.0) * std::sqrt(2.0 * M_PI) * normalCDF(-b / a) * b 
                       * (1.0 - c * bs * (1.0 - d * bs / 5.0) / 3.0);
            }
            
            a = a / 2.0;
            
            for (int i = 0; i < n; i++) {
                double xs = (a * (1.0 + x[i])) * (a * (1.0 + x[i]));
                double rs = std::sqrt(1.0 - xs);
                asr = -(bs / xs + h1 * k1) / 2.0;
                
                if (asr > -100.0) {
                    bvn += a * w[i] * std::exp(asr) * (std::exp(-h1 * k1 * (1.0 - rs) / (2.0 * (1.0 + rs))) / rs 
                           - (1.0 + c * xs * (1.0 + d * xs)));
                }
            }
            
            bvn = -bvn / (2.0 * M_PI);
        }
        
        if (rho > 0.0) {
            bvn += normalCDF(std::min(h1, k1));
        } else {
            bvn = -bvn;
            if (k1 > h1) {
                bvn += normalCDF(k1) - normalCDF(h1);
            }
        }
    }
    
    return std::max(0.0, std::min(1.0, bvn));
}

/**
 * phi函数：单步逼近
 */
double phi_bs(double S, double T, double gamma, double H, double X, 
             double r, double b, double sigma) {
    
    double lambda = -r + gamma * b + 0.5 * gamma * (gamma - 1.0) * sigma * sigma;
    double kappa = 2.0 * b / (sigma * sigma) + 2.0 * gamma - 1.0;
    
    double d = -(std::log(S / H) + (b + (gamma - 0.5) * sigma * sigma) * T) / (sigma * std::sqrt(T));
    
    double D = -(std::log(X * X / (S * H)) + (b + (gamma - 0.5) * sigma * sigma) * T) / (sigma * std::sqrt(T));
    
    double term1 = std::exp(lambda * T) * std::pow(S, gamma);
    double term2 = normalCDF(d) - std::pow(X / S, kappa) * normalCDF(D);
    
    return term1 * term2;
}

/**
 * psi函数：两步逼近
 */
double psi_bs(double S, double T, double gamma, double H, double X, double x, double t,
             double r, double b, double sigma) {
    
    double lambda = -r + gamma * b + 0.5 * gamma * (gamma - 1.0) * sigma * sigma;
    double kappa = 2.0 * b / (sigma * sigma) + 2.0 * gamma - 1.0;
    
    // 计算d1, d2, d3, d4
    double d1 = -(std::log(S / x) + (b + (gamma - 0.5) * sigma * sigma) * t) / (sigma * std::sqrt(t));
    double d2 = -(std::log(X * X / (S * x)) + (b + (gamma - 0.5) * sigma * sigma) * t) / (sigma * std::sqrt(t));
    double d3 = -(std::log(S / x) - (b + (gamma - 0.5) * sigma * sigma) * t) / (sigma * std::sqrt(t));
    double d4 = -(std::log(X * X / (S * x)) - (b + (gamma - 0.5) * sigma * sigma) * t) / (sigma * std::sqrt(t));
    
    // 计算D1, D2, D3, D4
    double D1 = -(std::log(S / H) + (b + (gamma - 0.5) * sigma * sigma) * T) / (sigma * std::sqrt(T));
    double D2 = -(std::log(X * X / (S * H)) + (b + (gamma - 0.5) * sigma * sigma) * T) / (sigma * std::sqrt(T));
    double D3 = -(std::log(x * x / (S * H)) + (b + (gamma - 0.5) * sigma * sigma) * T) / (sigma * std::sqrt(T));
    double D4 = -(std::log(S * x * x / (H * X * X)) + (b + (gamma - 0.5) * sigma * sigma) * T) / (sigma * std::sqrt(T));
    
    double rho = std::sqrt(t / T);
    
    double term1 = std::exp(lambda * T) * std::pow(S, gamma);
    double term2 = bivariateCDF(d1, D1, rho);
    double term3 = std::pow(X / S, kappa) * bivariateCDF(d2, D2, rho);
    double term4 = std::pow(x / S, kappa) * bivariateCDF(d3, D3, -rho);
    double term5 = std::pow(x / X, kappa) * bivariateCDF(d4, D4, -rho);
    
    return term1 * (term2 - term3 - term4 + term5);
}

/**
 * BS2002看涨期权定价
 */
double bs2002Call(double S, double K, double T, double r, double b, double sigma) {
    
    // 计算beta
    double beta = 0.5 - b / (sigma * sigma) + std::sqrt(std::pow(b / (sigma * sigma) - 0.5, 2) + 2.0 * r / (sigma * sigma));
    
    // 计算B_inf和B_0
    double B_inf = beta / (beta - 1.0) * K;
    double B_0 = std::max(K, r / (r - b) * K);
    
    // 计算h(T)
    double h_T = -(b * T + 2.0 * sigma * std::sqrt(T)) * K * K / ((B_inf - B_0) * B_0);
    
    // 计算触发价格X
    double X = B_0 + (B_inf - B_0) * (1.0 - std::exp(h_T));
    
    // 如果S >= X，立即行权
    if (S >= X) {
        return S - K;
    }
    
    // 计算alpha
    double alpha = (X - K) * std::pow(X, -beta);
    
    // 计算t（黄金分割点）
    double t = 0.5 * (std::sqrt(5.0) - 1.0) * T;
    
    // 计算h(T-t)
    double h_Tt = -(b * (T - t) + 2.0 * sigma * std::sqrt(T - t)) * K * K / ((B_inf - B_0) * B_0);
    
    // 计算x
    double x = B_0 + (B_inf - B_0) * (1.0 - std::exp(h_Tt));
    
    // 计算alpha(x)
    double alpha_x = (x - K) * std::pow(x, -beta);
    
    // 两步逼近公式
    double value1 = alpha * std::pow(S, beta) 
                  - alpha * phi_bs(S, t, beta, X, X, r, b, sigma) 
                  + phi_bs(S, t, 1, X, X, r, b, sigma) 
                  - phi_bs(S, t, 1, K, X, r, b, sigma) 
                  - K * phi_bs(S, t, 0, X, X, r, b, sigma) 
                  + K * phi_bs(S, t, 0, K, X, r, b, sigma) 
                  + alpha_x * phi_bs(S, t, beta, x, X, r, b, sigma);
    
    double value2 = -alpha_x * psi_bs(S, T, beta, x, X, x, t, r, b, sigma) 
                  + psi_bs(S, T, 1, x, X, x, t, r, b, sigma) 
                  - psi_bs(S, T, 1, K, X, x, t, r, b, sigma) 
                  - K * psi_bs(S, T, 0, x, X, x, t, r, b, sigma) 
                  + K * psi_bs(S, T, 0, K, X, x, t, r, b, sigma);
    
    return value1 + value2;
}

/**
 * BS2002美式期权定价（看涨和看跌）
 */
double bs2002AmericanOption(double S, double K, double T, double r, 
                           double sigma, double b, const std::string& optionType) {
    
    if (optionType == "C" || optionType == "c") {
        return bs2002Call(S, K, T, r, b, sigma);
    } else {
        // 看跌期权：使用put-call转换
        // Put(S, K, T, r, b, sigma) = Call(K, S, T, r-b, -b, sigma)
        double K1 = S;
        double S1 = K;
        double r1 = r - b;
        double b1 = -b;
        return bs2002Call(S1, K1, T, r1, b1, sigma);
    }
}

#endif // BS2002_H