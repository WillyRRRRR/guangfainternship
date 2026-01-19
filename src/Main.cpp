/**
 * main.cpp
 * 美式期权定价系统 - 主程序
 * 
 * 第一阶段：测试正态分布函数
 */

#include <iostream>
#include <iomanip>
#include "normal_dist.h"

using namespace std;

int main() {
    cout << "=== 美式期权定价系统 ===" << endl;
    cout << "第一步：验证正态分布函数\n" << endl;
    
    // 设置输出精度
    cout << fixed << setprecision(6);
    
    // 测试CDF
    cout << "测试标准正态分布CDF N(x):" << endl;
    cout << "N(0.0)    = " << normalCDF(0.0) << " (应该 ≈ 0.500000)" << endl;
    cout << "N(1.0)    = " << normalCDF(1.0) << " (应该 ≈ 0.841345)" << endl;
    cout << "N(1.96)   = " << normalCDF(1.96) << " (应该 ≈ 0.975000)" << endl;
    cout << "N(-1.96)  = " << normalCDF(-1.96) << " (应该 ≈ 0.025000)" << endl;
    cout << "N(2.576)  = " << normalCDF(2.576) << " (应该 ≈ 0.995000)" << endl;
    
    cout << "\n测试标准正态分布PDF n(x):" << endl;
    cout << "n(0.0)    = " << normalPDF(0.0) << " (应该 ≈ 0.398942)" << endl;
    cout << "n(1.0)    = " << normalPDF(1.0) << " (应该 ≈ 0.241971)" << endl;
    cout << "n(2.0)    = " << normalPDF(2.0) << " (应该 ≈ 0.053991)" << endl;
    
    cout << "\n✓ 正态分布函数测试完成！" << endl;
    
    return 0;
}