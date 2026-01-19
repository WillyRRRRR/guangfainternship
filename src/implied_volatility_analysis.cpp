/**
 * implied_volatility_analysis.cpp
 * 隐含波动率分析
 * 
 * 功能：
 * 1. 从市场价格反推隐含波动率
 * 2. 构建波动率微笑曲线
 * 3. 分析波动率偏斜
 */

#include <iostream>
#include <iomanip>
#include <vector>
#include <map>
#include <chrono>
#include "baw.h"
#include "greeks.h"
#include "volatility_tools.h"

using namespace std;
using namespace std::chrono;

struct OptionData {
    string symbol;
    double strikePrice;
    double marketPrice;
    double underlyingPrice;
    double timeToMaturity;
    string optionType;
    
    double impliedVol;
    double moneyness;  // K/S
};

int main() {
    cout << "=== 隐含波动率分析系统 ===" << endl;
    
    // 示例数据：不同行权价的期权市场价格
    vector<OptionData> options;
    
    double S = 3800.0;  // 标的价格
    double T = 0.25;    // 3个月到期
    double r = 0.02;
    double b = 0.0;
    
    // 模拟不同行权价的市场价格（真实数据应从CSV读取）
    vector<double> strikes = {3400, 3500, 3600, 3700, 3800, 3900, 4000, 4100, 4200};
    vector<double> marketPrices = {420, 335, 260, 195, 145, 105, 75, 52, 35};
    
    cout << "\n参数设置:" << endl;
    cout << "标的价格: " << S << endl;
    cout << "到期时间: " << T << " 年 (3个月)" << endl;
    cout << "无风险利率: " << r * 100 << "%" << endl;
    
    // 计算隐含波动率
    cout << "\n=== 计算隐含波动率 ===" << endl;
    cout << "行权价\t市价\t隐含波动率\tMoneyness\t状态" << endl;
    cout << "------\t----\t----------\t---------\t----" << endl;
    
    for (size_t i = 0; i < strikes.size(); i++) {
        OptionData opt;
        opt.strikePrice = strikes[i];
        opt.marketPrice = marketPrices[i];
        opt.underlyingPrice = S;
        opt.timeToMaturity = T;
        opt.optionType = "C";
        opt.moneyness = strikes[i] / S;
        
        // 使用二分法求解隐含波动率（更稳定）
        opt.impliedVol = impliedVolatilityBisection(
            opt.marketPrice,
            S,
            opt.strikePrice,
            T,
            r,
            b,
            "C",
            true  // 使用BAW
        );
        
        options.push_back(opt);
        
        string status;
        if (opt.moneyness < 0.95) status = "深度实值";
        else if (opt.moneyness < 1.0) status = "实值";
        else if (opt.moneyness < 1.05) status = "平值";
        else if (opt.moneyness < 1.10) status = "虚值";
        else status = "深度虚值";
        
        cout << fixed << setprecision(2);
        cout << opt.strikePrice << "\t"
             << opt.marketPrice << "\t"
             << (opt.impliedVol * 100) << "%\t\t"
             << opt.moneyness << "\t\t"
             << status << endl;
    }
    
    // 波动率微笑分析
    cout << "\n=== 波动率微笑分析 ===" << endl;
    
    double atmVol = 0.0;
    double minVol = 999.0;
    double maxVol = 0.0;
    
    for (const auto& opt : options) {
        if (!std::isnan(opt.impliedVol)) {
            if (std::abs(opt.moneyness - 1.0) < 0.05) {
                atmVol = opt.impliedVol;  // 平值期权波动率
            }
            minVol = min(minVol, opt.impliedVol);
            maxVol = max(maxVol, opt.impliedVol);
        }
    }
    
    cout << "平值波动率 (ATM): " << (atmVol * 100) << "%" << endl;
    cout << "最低波动率: " << (minVol * 100) << "%" << endl;
    cout << "最高波动率: " << (maxVol * 100) << "%" << endl;
    cout << "波动率范围: " << ((maxVol - minVol) * 100) << "%" << endl;
    
    // 波动率偏斜
    double leftSkew = 0.0;   // 实值期权平均波动率
    double rightSkew = 0.0;  // 虚值期权平均波动率
    int leftCount = 0;
    int rightCount = 0;
    
    for (const auto& opt : options) {
        if (!std::isnan(opt.impliedVol)) {
            if (opt.moneyness < 0.95) {
                leftSkew += opt.impliedVol;
                leftCount++;
            } else if (opt.moneyness > 1.05) {
                rightSkew += opt.impliedVol;
                rightCount++;
            }
        }
    }
    
    if (leftCount > 0) leftSkew /= leftCount;
    if (rightCount > 0) rightSkew /= rightCount;
    
    cout << "\n波动率偏斜:" << endl;
    cout << "实值期权平均波动率: " << (leftSkew * 100) << "%" << endl;
    cout << "虚值期权平均波动率: " << (rightSkew * 100) << "%" << endl;
    
    if (leftSkew > rightSkew) {
        cout << "偏斜方向: 左偏（实值波动率 > 虚值波动率）" << endl;
        cout << "市场特征: 看跌偏好，尾部风险溢价" << endl;
    } else {
        cout << "偏斜方向: 右偏（虚值波动率 > 实值波动率）" << endl;
        cout << "市场特征: 看涨偏好" << endl;
    }
    
    // 性能测试
    cout << "\n=== 隐含波动率求解性能 ===" << endl;
    int testCount = 1000;
    cout << "测试求解 " << testCount << " 次隐含波动率..." << endl;
    
    auto start = high_resolution_clock::now();
    
    for (int i = 0; i < testCount; i++) {
        impliedVolatilityBisection(150, 3800, 3800, 0.25, 0.02, 0.0, "C", true);
    }
    
    auto end = high_resolution_clock::now();
    auto duration = duration_cast<milliseconds>(end - start);
    
    cout << "总耗时: " << duration.count() << " 毫秒" << endl;
    cout << "平均: " << ((double)duration.count() / testCount) << " 毫秒/次" << endl;
    cout << "每秒可求解: " << (int)(testCount * 1000.0 / duration.count()) << " 次" << endl;
    
    cout << "\n✓ 隐含波动率分析完成！" << endl;
    
    cout << "\n实际应用:" << endl;
    cout << "1. 波动率微笑识别市场情绪和风险偏好" << endl;
    cout << "2. 波动率套利：买入低IV期权，卖出高IV期权" << endl;
    cout << "3. 波动率曲面用于定价非标准期权" << endl;
    cout << "4. 动态调整对冲策略" << endl;
    
    return 0;
}
