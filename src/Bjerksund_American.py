# -*- coding: utf-8 -*-
"""
Created on Fri Dec 20 15:48:59 2024

@author: hmy
"""
import numpy as np
import scipy.stats as stats
from scipy.optimize import brentq, newton
# 美式期权 Bjerksund and Stensland定价



#适用r>0且b<r

#%%1993版

def flat_American_call(S, K, T, r, b, sigma):
    
    beta =  (0.5 - b/sigma**2) + np.sqrt((b/sigma**2 - 0.5)**2 + 2*r/sigma**2)
    
    B_0 = np.maximum(K, (r/(r - b)*K))
    
    B_inf = beta/(beta - 1)*K
    
    h_T = -(b*T + 2*sigma*np.sqrt(T)) * (K**2/((B_inf - B_0)*B_0))
    
    X = B_0 + (B_inf - B_0) * (1 - np.exp(h_T)) #barrier_price
    
    alpha =  (X - K) * X**(-beta)
    
    def phi(S, T, gamma, H, X):
        
        lambd = -r + gamma*b + 0.5*gamma*(gamma - 1)*sigma**2       
        kappa = 2*b/sigma**2 + 2*gamma - 1
        a1 = (np.log(S/H) + (b + (gamma - 0.5)*sigma**2)*T)/(sigma*np.sqrt(T))
        a2 = (np.log(X**2/(S*H)) + (b + (gamma - 0.5)*sigma**2)*T)/(sigma*np.sqrt(T))
        
        return np.exp(lambd*T) * (S**gamma) * (stats.norm.cdf(-a1) - (X/S)**kappa*stats.norm.cdf(-a2))
        
    if(S >= X):       
        return S - K
    
    
    else:
        value = alpha*S**beta - alpha*phi(S, T, beta, X, X) + phi(S, T, 1, X, X) - phi(S, T, 1, K, X) - K * phi(S, T, 0, X, X) + K * phi(S, T, 0, K, X)
    
        return value
    
    
def flat_American_1993(CP, S, K, T, r, b, sigma):
    if (CP == "C"):
        return flat_American_call(S, K, T, r, b, sigma)
    elif (CP == "P"):
        K1 = S
        S1 = K
        r1 = r-b
        b1 = -b
        return flat_American_call(S1, K1, T, r1, b1, sigma)

    
#flat_American_1993(CP="C",S=90,K=100,T=0.25,r=0.12,b=-0.04,sigma=0.2)
def ImpliedVolatility_flat_1993(CP, S, K, T, r, b, OptionValue, method):
    def difference(sigma):
        return flat_American_1993(CP, S, K, T, r, b, sigma) - OptionValue
    
    if(method == "newton"):
        #设定初始值和精度
        return newton(difference, 0.1, tol = 1e-5)
    elif(method == "brentq"):
        #设定IV初始范围0.001-2
        return brentq(difference, 0.0001, 2)
    else:
        return "Method is wrong!"

'''
def Greeks_BAW(CP, S, X, sigma, T, r, b, pct_change):
    
    option_value = BAW(CP, S, X, sigma, T, r, b)
    delta = (BAW(CP, S + S*pct_change, X, sigma, T, r, b) - BAW(CP, S - S*pct_change, X, sigma, T, r, b)) / (2*S*pct_change)
    gamma = (BAW(CP, S + S*pct_change, X, sigma, T, r, b) + BAW(CP, S - S*pct_change, X, sigma, T, r, b) - 2*BAW(CP, S, X, sigma, T, r, b))/((S*pct_change)**2)
    vega = (BAW(CP, S, X, sigma + sigma*pct_change, T, r, b) - BAW(CP, S, X, sigma - sigma*pct_change, T, r, b))/(2*sigma*pct_change)
    #theta因为表示的是时间流逝，所+—号是反过来的
    theta = (BAW(CP, S, X, sigma, T-T*pct_change, r, b) - BAW(CP, S, X, sigma, T+T*pct_change, r, b))/(2*T*pct_change) 
    if b != 0:
        rho = (BAW(CP,S,X,sigma,T,r+r*pct_change,b+r*pct_change) - BAW(CP,S,X,sigma,T,r-r*pct_change,b-r*pct_change))/(2*r*pct_change)
    else:
        rho = (BAW(CP,S,X,sigma,T,r+r*pct_change,b) - BAW(CP,S,X,sigma,T,r-r*pct_change,b))/(2*r*pct_change)
        
    greeks = {"option_value":option_value,"delta":delta,"gamma":gamma,"vega":vega,"theta":theta,"rho":rho}
    return greeks
'''


#%% 2002版

def two_step_American_call(S, K, T, r, b, sigma):
    
    beta =  (0.5 - b/sigma**2) + np.sqrt((b/sigma**2 - 0.5)**2 + 2*r/sigma**2)
    
    B_0 = np.maximum(K, (r/(r - b)*K))
    
    B_inf = beta/(beta - 1)*K
        
    
    def h(t):
        return -(b*t + 2*sigma*np.sqrt(t)) * (K**2/((B_inf - B_0)*B_0))
    
    def X_star(t):
        return B_0 + (B_inf - B_0) * (1 - np.exp(h(t))) #barrier_price
    
    def alpha(x):
        return (x - K) * x**(-beta)
    
    t = 0.5*(np.sqrt(5) - 1) * T
    X = X_star(T)
    x = X_star(T-t)
    
    def phi(S, T, gamma, H, X):
        
        lambd = -r + gamma*b + 0.5*gamma*(gamma - 1)*sigma**2       
        kappa = 2*b/sigma**2 + 2*gamma - 1
        a1 = (np.log(S/H) + (b + (gamma - 0.5)*sigma**2)*T)/(sigma*np.sqrt(T))
        a2 = (np.log(X**2/(S*H)) + (b + (gamma - 0.5)*sigma**2)*T)/(sigma*np.sqrt(T))
        
        return np.exp(lambd*T) * (S**gamma) * (stats.norm.cdf(-a1) - (X/S)**kappa*stats.norm.cdf(-a2))
    
    #标准二元分布累积函数
    
    def M(a, b, rho):
        # 标准二元分布函数的累积分布函数
        mean = np.array([0, 0])
        cov = np.array([[1, rho], [rho, 1]])
        return stats.multivariate_normal(mean, cov).cdf([a, b])
    
    def psi (S, T, gamma, H, X, x, t):
        
        lambd = -r + gamma*b + 0.5*gamma*(gamma - 1)*sigma**2       
        kappa = 2*b/sigma**2 + 2*gamma - 1
        d1 = -(np.log(S/x) + (b + (gamma-0.5)*sigma**2)*t)/(sigma*np.sqrt(t))
        d2 = -(np.log(X**2/(S*x)) + (b + (gamma-0.5)*sigma**2)*t)/(sigma*np.sqrt(t))
        d3 = -(np.log(S/x) - (b + (gamma-0.5)*sigma**2)*t)/(sigma*np.sqrt(t))
        d4 = -(np.log(X**2/(S*x)) - (b + (gamma-0.5)*sigma**2)*t)/(sigma*np.sqrt(t))
        D1 = -(np.log(S/H) + (b + (gamma-0.5)*sigma**2)*T)/(sigma*np.sqrt(T))
        D2 = -(np.log(X**2/(S*H)) + (b + (gamma-0.5)*sigma**2)*T)/(sigma*np.sqrt(T))
        D3 = -(np.log(x**2/(S*H)) + (b + (gamma-0.5)*sigma**2)*T)/(sigma*np.sqrt(T))
        D4 = -(np.log((S*x**2)/(H*X**2)) + (b + (gamma-0.5)*sigma**2)*T)/(sigma*np.sqrt(T))
        
        
        return np.exp(lambd*T) * (S**gamma) * (M(d1,D1,np.sqrt(t/T)) - (X/S)**kappa*M(d2,D2,np.sqrt(t/T)) - (x/S)**kappa*M(d3,D3,-np.sqrt(t/T)) + (x/X)**kappa*M(d4,D4,-np.sqrt(t/T)))
        
    
    if(S >= X):       
        return S - K
    
    
    else:
        value1 = alpha(X)*S**beta - alpha(X)*phi(S, t, beta, X, X) + phi(S, t, 1, X, X) - phi(S, t, 1, x, X) - K*phi(S, t, 0, X, X) + K*phi(S, t, 0, x, X) + alpha(x)*phi(S, t, beta, x, X)
        value2 = -alpha(x)*psi(S, T, beta, x, X, x, t) + psi(S, T, 1, x, X, x, t) - psi(S, T, 1, K, X, x, t) - K*psi(S, T, 0, x, X, x, t) + K*psi(S, T, 0, K, X, x, t)
        
        return value1+value2
    
    
def two_step_American_2002(CP, S, K, T, r, b, sigma):
    if (CP == "C"):
        return two_step_American_call(S, K, T, r, b, sigma)
    elif (CP == "P"):
        K1 = S
        S1 = K
        r1 = r-b
        b1 = -b
        return two_step_American_call(S1, K1, T, r1, b1, sigma)


def ImpliedVolatility_two_step_2002(CP, S, K, T, r, b, OptionValue, method):
    def difference(sigma):
        return two_step_American_2002(CP, S, K, T, r, b, sigma) - OptionValue
    
    if(method == "newton"):
        #设定初始值和精度
        return newton(difference, 0.1, tol = 1e-5)
    elif(method == "brentq"):
        #设定IV初始范围0.001-2
        return brentq(difference, 0.001, 2)
    else:
        return "Method is wrong!"


#%%

CP = "P"
S = 100
K = 100
T = 1
r = 0.0002
b = 0.0001
sigma = 0.2
    
print(flat_American_1993(CP, S, K, T, r, b, sigma))
print(two_step_American_2002(CP, S, K, T, r, b, sigma))
