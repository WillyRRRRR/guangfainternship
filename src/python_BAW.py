import sys
sys.path.append('D:/american_option')  # 根据你的实际路径调整

try:
    from BAW_American import BAW
    
    print("=== Python BAW测试 ===")
    
    # 测试参数（与C++完全一致）
    S = 100.0
    K = 100.0
    T = 1.0
    r = 0.05
    b = 0.0
    sigma = 0.20
    
    print(f"\n测试参数:")
    print(f"S={S}, K={K}, T={T}, r={r}, b={b}, sigma={sigma}")
    
    # 计算看涨期权
    call_price = BAW(CP="C", S=S, X=K, sigma=sigma, T=T, r=r, b=b, opt_method="newton")
    print(f"\nPython看涨期权价格: {call_price:.4f}")
    
    # 计算看跌期权
    put_price = BAW(CP="P", S=S, X=K, sigma=sigma, T=T, r=r, b=b, opt_method="newton")
    print(f"Python看跌期权价格:  {put_price:.4f}")
    
    # 对比C++结果
    print(f"\n与C++对比:")
    print(f"C++看涨: 7.6921")
    print(f"Python看涨: {call_price:.4f}")
    print(f"差异: {abs(call_price - 7.6921):.6f}")
    
    print(f"\nC++看跌: 7.6921")
    print(f"Python看跌: {put_price:.4f}")
    print(f"差异: {abs(put_price - 7.6921):.6f}")
    
except Exception as e:
    print(f"错误: {e}")
    import traceback
    traceback.print_exc()