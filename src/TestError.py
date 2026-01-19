from Bjerksund_American import two_step_American_2002
from BAW_American import BAW

S = 100
K = 100
T = 1
r = 0.05
b = 0
sigma = 0.2

baw_call = BAW(CP="C", S=S, X=K, sigma=sigma, T=T, r=r, b=b, opt_method="newton")
bs2002_call = two_step_American_2002(CP="C", S=S, K=K, T=T, r=r, b=b, sigma=sigma)

print(f"Python BAW Call: {baw_call:.4f}")
print(f"Python BS2002 Call: {bs2002_call:.4f}")
print(f"Python差异: {abs(baw_call - bs2002_call):.4f}")