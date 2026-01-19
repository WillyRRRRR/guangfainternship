import sys
sys.path.append('D:/american_option/src')  # 根据实际路径调整
from BAW_American import BAW
import time

print("=== Python BAW性能测试 ===")

# 测试参数
NUM_CALCULATIONS = 10000

print(f"\n测试配置：")
print(f"计算次数: {NUM_CALCULATIONS}")
print(f"参数: S=100, K=100, T=1, r=0.05, sigma=0.20, b=0")

# 预热
print("\n预热...")
for i in range(100):
    BAW(CP="C", S=100, X=100, sigma=0.20, T=1, r=0.05, b=0, opt_method="newton")

# 测试看涨期权
print("\n开始测试看涨期权...")
prices = []
start_time = time.time()

for i in range(NUM_CALCULATIONS):
    price = BAW(CP="C", S=100, X=100, sigma=0.20, T=1, r=0.05, b=0, opt_method="newton")
    prices.append(price)

end_time = time.time()
duration_ms = (end_time - start_time) * 1000

print("完成！")
print(f"\n结果：")
print(f"期权价格: {prices[0]:.4f}")
print(f"总耗时: {duration_ms:.1f} 毫秒")
print(f"平均每次: {duration_ms / NUM_CALCULATIONS:.4f} 毫秒")
print(f"每秒计算次数: {int(NUM_CALCULATIONS * 1000 / duration_ms)}")

# 测试看跌期权
prices = []
print("\n开始测试看跌期权...")
start_time = time.time()

for i in range(NUM_CALCULATIONS):
    price = BAW(CP="P", S=100, X=100, sigma=0.20, T=1, r=0.05, b=0, opt_method="newton")
    prices.append(price)

end_time = time.time()
duration_ms = (end_time - start_time) * 1000

print("完成！")
print(f"\n结果：")
print(f"期权价格: {prices[0]:.4f}")
print(f"总耗时: {duration_ms:.1f} 毫秒")
print(f"平均每次: {duration_ms / NUM_CALCULATIONS:.4f} 毫秒")
print(f"每秒计算次数: {int(NUM_CALCULATIONS * 1000 / duration_ms)}")

# 测试不同参数组合
print("\n=== 批量测试不同参数 ===")
prices = []
combinations = 0

start_time = time.time()

for S in range(80, 121, 5):
    for K in range(90, 111, 5):
        for T in [0.25, 0.5, 0.75, 1.0]:
            price = BAW(CP="C", S=S, X=K, sigma=0.20, T=T, r=0.05, b=0, opt_method="newton")
            prices.append(price)
            combinations += 1

end_time = time.time()
duration_ms = (end_time - start_time) * 1000

print(f"测试组合数: {combinations}")
print(f"总耗时: {duration_ms:.1f} 毫秒")
print(f"平均每次: {duration_ms / combinations:.4f} 毫秒")

print("\n✓ 性能测试完成！")
print("\n请对比C++版本的结果...")