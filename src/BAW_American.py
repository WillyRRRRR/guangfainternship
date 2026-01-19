# -*- coding: utf-8 -*-
"""
Created on Tue Dec 17 15:24:56 2024
美式期权BAW定价
@author: hmy
"""

import numpy as np
import scipy.stats as stats
from numpy import sqrt, exp
import scipy.optimize as opt
from scipy.optimize import brentq, newton
import matplotlib.pyplot as plt
import numba
import math
import warnings
warnings.filterwarnings("ignore")
plt.rcParams['font.sans-serif'] = ['SimHei']
plt.rcParams['axes.unicode_minus'] = False

#exp(-r*T) 改成贴现曲线函数 exp(-r(T) * T)
#sigma改成波动率曲线

def BSM(CP, S, X, sigma, T, r, b):
    '''
    Parameters
    ----------
    CP : TYPE
        DESCRIPTION.
    S : TYPE
        DESCRIPTION.
    X : TYPE
        DESCRIPTION.
    sigma : TYPE
        DESCRIPTION.
    T : TYPE
        DESCRIPTION.
    r : TYPE
        DESCRIPTION.
    b : TYPE
        b = r, 无股利模型
        b = 0, 期货期权，black76
        b = r-q,支付股利模型
        b = r-r_f,外汇期权

    Returns
    -------
    None.

    '''
    d1 = (np.log(S/X) + (b + sigma**2/2)*T) / (sigma * sqrt(T))
    d2 = d1 - sigma * sqrt(T)
    if (CP == "C"):
        value = S * exp((b - r) * T) * stats.norm.cdf(d1) - X * exp(-r*T) * stats.norm.cdf(d2)
    else:
        value = value = -S * exp((b - r) * T) * stats.norm.cdf(-d1) + X * exp(-r*T) * stats.norm.cdf(-d2)
    
    return value


def find_Sx(CP, X, sigma, T, r, b, ITERATION_MAX_ERROR = 0.00001):
    M = 2 * r / sigma**2
    N = 2 * b / sigma**2
    K = 1 - exp(-r*T)
    q1 = (-(N-1) - sqrt((N-1)**2 + 4*M/K))/2
    q2 = (-(N-1) + sqrt((N-1)**2 + 4*M/K))/2
    
    if (CP == "C"):
        S_infinite = X / (1-2*(-(N-1) + sqrt((N-1)**2 + 4*M))**-1)
        h2 = -(b*T + 2*sigma*sqrt(T)) * X / (S_infinite - X)
        
        Si = X + (S_infinite - X) * (1 - exp(h2)) 
        LHS = Si - X
        d1 = (np.log(Si/X) + (b + sigma**2/2)*T) / (sigma * sqrt(T))
        RHS = BSM("C", Si, X, sigma, T, r, b) + (1 - exp((b-r)*T) * stats.norm.cdf(d1)) * Si / q2
        #bi：迭代使用初始斜率
        bi = exp((b-r)*T) * stats.norm.cdf(d1) * (1 - 1/q2) + (1 - (exp((b-r)*T) * stats.norm.pdf(d1))/sigma/sqrt(T))/q2
        
        while np.abs((LHS - RHS)/X) > ITERATION_MAX_ERROR:
            Si = (X + RHS - bi * Si) / (1 - bi)
            LHS = Si - X
            d1 = (np.log(Si/X) + (b + sigma**2/2)*T) / (sigma * sqrt(T))
            RHS = BSM("C", Si, X, sigma, T, r, b) + (1 - exp((b-r)*T) * stats.norm.cdf(d1)) * Si / q2
            #bi：迭代使用初始斜率
            bi = exp((b-r)*T) * stats.norm.cdf(d1) * (1 - 1/q2) + (1 - (exp((b-r)*T) * stats.norm.pdf(d1))/sigma/sqrt(T))/q2
            
        return Si
    
    else:
        S_infinite = X / (1-2*(-(N-1) - sqrt((N-1)**2 + 4*M))**-1)
        h1 = -(b*T - 2*sigma*sqrt(T)) * X / (X - S_infinite)
        
        Si = S_infinite + (X - S_infinite) * exp(h1)
        LHS = X - Si
        d1 = (np.log(Si/X) + (b + sigma**2/2)*T) / (sigma * sqrt(T))
        RHS = BSM("P", Si, X, sigma, T, r, b) - (1 - exp((b-r)*T) * stats.norm.cdf(-d1)) * Si / q1
        #bi：迭代使用初始斜率
        bi = -exp((b-r)*T) * stats.norm.cdf(-d1) * (1 - 1/q1) - (1 + (exp((b-r)*T) * stats.norm.pdf(-d1))/sigma/sqrt(T))/q1
        
        while np.abs((LHS - RHS)/X) > ITERATION_MAX_ERROR:
            Si = (X - RHS  + bi * Si) / (1 + bi)
            #print(f"Si的值迭代为{Si}")
            LHS = X - Si
            d1 = (np.log(Si/X) + (b + sigma**2/2)*T) / (sigma* sqrt(T))
            RHS = BSM("P", Si, X, sigma, T, r, b) - (1 - exp((b-r)*T) * stats.norm.cdf(-d1)) * Si / q1
            bi = -exp((b-r)*T) * stats.norm.cdf(-d1) * (1 - 1/q1) - (1 + (exp((b-r)*T) * stats.norm.pdf(-d1))/sigma/sqrt(T))/q1
        
        return Si





def find_Sx_func(CP, S, X, sigma, T, r, b):  #opt版本的迭代
    M = 2 * r / sigma**2
    N = 2 * b / sigma**2
    K = 1 - exp(-r*T)
    q1 = (-(N-1) - sqrt((N-1)**2 + 4*M/K))/2
    q2 = (-(N-1) + sqrt((N-1)**2 + 4*M/K))/2
    d1 = (np.log(S/X) + (b + sigma**2/2)*T) / (sigma * sqrt(T))
    
    if CP == "C":
        LHS = S - X
        RHS = BSM("C", S, X, sigma, T, r, b) + (1 - exp((b-r)*T) * stats.norm.cdf(d1)) * S / q2
        y = (RHS - LHS)**2    
    else:
        LHS = X - S
        RHS = BSM("P", S, X, sigma, T, r, b) - (1 - exp((b-r)*T) * stats.norm.cdf(-d1)) * S / q1
        y = (RHS - LHS)**2
        
    return y

def find_Sx_opt(CP, S, X, sigma, T, r, b):
    start = S #随便给一个S的初始值，或者其他值都行
    func = lambda S:find_Sx_func(CP, S, X, sigma, T, r, b)
    Si = opt.fmin(func, start) #直接做掉包侠
    
    return Si


#其他greeks需用差分法求解
def BAW(CP, S, X, sigma, T ,r, b, opt_method):
    
    if b > r :#b>r时，美式期权价值和欧式期权相同
        value = BSM(CP, S, X, sigma, T, r, b)

    else:
        M = 2 * r / sigma**2
        N = 2 * b / sigma**2
        K = 1 - exp(-r*T)
        
        #求S^*
        if opt_method =="newton":  #若为牛顿法就用第一种迭代
            Si = find_Sx(CP, X, sigma, T, r, b, ITERATION_MAX_ERROR = 0.00001)
        elif opt_method =="scipy": #若不为牛顿法，其他方法这里就是scipy的优化方法
            Si = find_Sx_opt(CP, S, X, sigma, T, r, b)
            
        d1 = (np.log(Si/X) + (b + sigma**2/2)*T) / (sigma* sqrt(T))
        #d11 = (np.log(S/X) + (b + sigma**2/2)*T) / (sigma* sqrt(T))
        
        if CP == "C":   
            q2 = (-(N-1) + sqrt((N-1)**2 + 4*M/K))/2
            A2 = Si/q2 * (1- exp((b-r)*T) * stats.norm.cdf(d1))
            
            if S < Si:
                value = BSM(CP, S, X, sigma, T, r, b) + A2 * (S/Si)**q2
                #delta = stats.norm.cdf(d11) + (1 - exp((b-r)*T) * stats.norm.cdf(d1)) * (S/Si)**(q2-1)
                #gamma = np.exp(-0.5*d11**2) / np.sqrt(2*np.pi) / (S*sigma*np.sqrt(T)) + (1 - exp((b-r)*T) * stats.norm.cdf(d1)) * (q2-1)/Si * (S/Si)**(q2-2)
            else:
                value = S - X
                #delta = 1
                #gamma = 0

        else:
            q1 = (-(N-1) - sqrt((N-1)**2 + 4*M/K))/2
            A1 = - Si/q1 * (1 - exp((b-r)*T) * stats.norm.cdf(-d1))
            if S > Si:
                value = BSM(CP, S, X, sigma, T, r, b) + A1 * (S/Si)**q1
                #delta = -stats.norm.cdf(-d11) - (1 - exp((b-r)*T) * stats.norm.cdf(-d1)) * (S/Si)**(q1-1)
                #gamma = np.exp(-0.5*d11**2) / np.sqrt(2*np.pi) / (S*sigma*np.sqrt(T)) - (1 - exp((b-r)*T) * stats.norm.cdf(-d1)) * (q1-1)/Si * (S/Si)**(q1-2)
        
            else:
                value = X - S
                #delta = -1
                #gamma = 0
        
    #return value, delta, gamma, Si
    return value



def ImpliedVolatility_BAW(CP, S, K, T, r, b, OptionValue, method):
    def difference(sigma):
        return BAW(CP, S, K, sigma, T ,r, b, opt_method = "newton") - OptionValue
    
    if(method == "newton"):
        #设定初始值和精度
        return newton(difference, 0.1, tol = 1e-5)
    elif(method == "brentq"):
        #设定IV初始范围0.001-2
        return brentq(difference, 0.0001, 2)
    else:
        return "Method is wrong!"


def Greeks_BAW(CP, S, X, sigma, T, r, b, pct_change, opt_method = "newton"):
    
    option_value = BAW(CP, S, X, sigma, T, r, b, opt_method)
    delta = (BAW(CP, S+S*pct_change, X, sigma, T, r, b, opt_method) - BAW(CP, S-S*pct_change, X, sigma, T, r, b, opt_method)) / (2*S*pct_change)
    gamma = (BAW(CP, S+S*pct_change, X, sigma, T, r, b, opt_method) + BAW(CP, S-S*pct_change, X, sigma, T, r, b, opt_method) - 2*BAW(CP, S, X, sigma, T, r, b, opt_method))/((S*pct_change)**2)
    vega = (BAW(CP, S, X, sigma+sigma*pct_change, T, r, b, opt_method) - BAW(CP, S, X, sigma-sigma*pct_change, T, r, b, opt_method))/(2*sigma*pct_change)
    #theta因为表示的是时间流逝，所+—号是反过来的
    theta = (BAW(CP, S, X, sigma, T-T*pct_change, r, b, opt_method) - BAW(CP, S, X, sigma, T+T*pct_change, r, b, opt_method))/(2*T*pct_change) 
    if b != 0:
        rho = (BAW(CP,S,X,sigma,T,r+r*pct_change,b+r*pct_change, opt_method) - BAW(CP,S,X,sigma,T,r-r*pct_change,b-r*pct_change, opt_method))/(2*r*pct_change)
    else:
        rho = (BAW(CP,S,X,sigma,T,r+r*pct_change,b, opt_method) - BAW(CP,S,X,sigma,T,r-r*pct_change,b, opt_method))/(2*r*pct_change)
        
    greeks = {"option_value":option_value,"delta":delta,"gamma":gamma,"vega":vega,"theta":theta,"rho":rho}
    return greeks



#%%
BAW(CP="C",S=120,X=100,sigma=0.2,T=0.25,r=0.12,b=-0.04,opt_method="scipy")

