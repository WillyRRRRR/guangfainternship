/**
 * normal_dist.h
 * 标准正态分布函数 - 期权定价的基础数学工具
 * 
 * 作者: 任致纬
 * 日期: 2025-01-17
 */

#ifndef NORMAL_DIST_H
#define NORMAL_DIST_H

#include <cmath>

/**
 * 标准正态分布的累积分布函数 (CDF)
 * 计算 P(X <= x)，其中 X ~ N(0,1)
 * 
 * 使用C++标准库的erfc函数实现，精度约15位小数
 * 
 * @param x 标准正态分布的变量值
 * @return 累积概率值，范围 [0, 1]
 * 
 * 原理：N(x) = 0.5 * erfc(-x/√2)
 * 其中 erfc(x) = 2/√π * ∫[x,∞] e^(-t²) dt
 */
inline double normalCDF(double x) {
    return 0.5 * std::erfc(-x / std::sqrt(2.0));
}

/**
 * 标准正态分布的概率密度函数 (PDF)
 * 计算概率密度 f(x) = (1/√(2π)) * e^(-x²/2)
 * 
 * @param x 标准正态分布的变量值
 * @return 概率密度值
 */
inline double normalPDF(double x) {
    static const double INV_SQRT_2PI = 0.3989422804014327; // 1/√(2π)
    return INV_SQRT_2PI * std::exp(-0.5 * x * x);
}

#endif // NORMAL_DIST_H