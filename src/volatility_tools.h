/**
 * volatility_tools.h
 * 波动率计算工具
 * 
 * 功能：
 * 1. 历史波动率计算
 * 2. 隐含波动率求解（牛顿法）
 */

#ifndef VOLATILITY_TOOLS_H
#define VOLATILITY_TOOLS_H

#include <cmath>
#include <vector>
#include <algorithm>
#include "baw.h"
#include "black_scholes.h"

/**
 * 计算历史波动率（年化）
 * 
 * @param prices 价格序列
 * @return 年化波动率
 */
double calculateHistoricalVolatility(const std::vector<double>& prices) {
    if (prices.size() < 2) return 0.20;  // 默认20%
    
    std::vector<double> returns;
    
    // 计算对数收益率
    for (size_t i = 1; i < prices.size(); i++) {
        if (prices[i] > 0 && prices[i-1] > 0) {
            double logReturn = std::log(prices[i] / prices[i-1]);
            returns.push_back(logReturn);
        }
    }
    
    if (returns.empty()) return 0.20;
    
    // 计算均值
    double mean = 0.0;
    for (double r : returns) {
        mean += r;
    }
    mean /= returns.size();
    
    // 计算标准差
    double variance = 0.0;
    for (double r : returns) {
        variance += (r - mean) * (r - mean);
    }
    variance /= (returns.size() - 1);
    
    // 年化波动率（假设252个交易日）
    double dailyVol = std::sqrt(variance);
    double annualVol = dailyVol * std::sqrt(252.0);
    
    // 限制在合理范围内
    return std::max(0.05, std::min(2.0, annualVol));
}

/**
 * 使用牛顿法求解隐含波动率
 * 
 * @param marketPrice 市场价格
 * @param S 标的价格
 * @param K 行权价
 * @param T 到期时间
 * @param r 无风险利率
 * @param b cost of carry
 * @param optionType "C"或"P"
 * @param useBAW 是否使用BAW（true）还是BS（false）
 * @return 隐含波动率，失败返回NaN
 */
double impliedVolatility(double marketPrice, double S, double K, double T, 
                        double r, double b, const std::string& optionType,
                        bool useBAW = true) {
    
    // 初始猜测
    double sigma = 0.20;
    const int MAX_ITER = 100;
    const double TOL = 1e-6;
    const double MIN_SIGMA = 0.01;
    const double MAX_SIGMA = 5.0;
    
    for (int i = 0; i < MAX_ITER; i++) {
        // 计算理论价格
        double theoreticalPrice;
        if (useBAW) {
            theoreticalPrice = bawAmericanOption(S, K, T, r, sigma, b, optionType);
        } else {
            theoreticalPrice = blackScholes(S, K, T, r, sigma, b, optionType);
        }
        
        // 检查是否收敛
        double priceDiff = theoreticalPrice - marketPrice;
        if (std::abs(priceDiff) < TOL) {
            return sigma;
        }
        
        // 计算Vega（对sigma的导数）
        double dSigma = 0.001;
        double priceUp, priceDown;
        
        if (useBAW) {
            priceUp = bawAmericanOption(S, K, T, r, sigma + dSigma, b, optionType);
            priceDown = bawAmericanOption(S, K, T, r, sigma - dSigma, b, optionType);
        } else {
            priceUp = blackScholes(S, K, T, r, sigma + dSigma, b, optionType);
            priceDown = blackScholes(S, K, T, r, sigma - dSigma, b, optionType);
        }
        
        double vega = (priceUp - priceDown) / (2.0 * dSigma);
        
        // 避免除以0
        if (std::abs(vega) < 1e-10) {
            break;
        }
        
        // 牛顿迭代
        double sigmaNew = sigma - priceDiff / vega;
        
        // 边界保护
        sigmaNew = std::max(MIN_SIGMA, std::min(MAX_SIGMA, sigmaNew));
        
        // 检查变化
        if (std::abs(sigmaNew - sigma) < TOL) {
            return sigmaNew;
        }
        
        sigma = sigmaNew;
    }
    
    // 未收敛，返回NaN
    return std::numeric_limits<double>::quiet_NaN();
}

/**
 * 快速估计隐含波动率（使用二分法，更稳定）
 */
double impliedVolatilityBisection(double marketPrice, double S, double K, double T,
                                  double r, double b, const std::string& optionType,
                                  bool useBAW = true) {
    
    const int MAX_ITER = 50;
    const double TOL = 1e-6;
    
    double sigmaLow = 0.01;
    double sigmaHigh = 5.0;
    
    // 检查边界
    double priceLow, priceHigh;
    if (useBAW) {
        priceLow = bawAmericanOption(S, K, T, r, sigmaLow, b, optionType);
        priceHigh = bawAmericanOption(S, K, T, r, sigmaHigh, b, optionType);
    } else {
        priceLow = blackScholes(S, K, T, r, sigmaLow, b, optionType);
        priceHigh = blackScholes(S, K, T, r, sigmaHigh, b, optionType);
    }
    
    // 市场价格不在合理范围内
    if (marketPrice < priceLow || marketPrice > priceHigh) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    
    // 二分法
    for (int i = 0; i < MAX_ITER; i++) {
        double sigmaMid = (sigmaLow + sigmaHigh) / 2.0;
        
        double priceMid;
        if (useBAW) {
            priceMid = bawAmericanOption(S, K, T, r, sigmaMid, b, optionType);
        } else {
            priceMid = blackScholes(S, K, T, r, sigmaMid, b, optionType);
        }
        
        if (std::abs(priceMid - marketPrice) < TOL) {
            return sigmaMid;
        }
        
        if (priceMid < marketPrice) {
            sigmaLow = sigmaMid;
        } else {
            sigmaHigh = sigmaMid;
        }
        
        if (sigmaHigh - sigmaLow < TOL) {
            return sigmaMid;
        }
    }
    
    return (sigmaLow + sigmaHigh) / 2.0;
}

#endif // VOLATILITY_TOOLS_H