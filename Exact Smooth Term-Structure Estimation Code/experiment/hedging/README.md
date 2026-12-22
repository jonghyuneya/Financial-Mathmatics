# 13년 USD 지급 스왑의 헤지

[Filipović & Willems, §4.1](https://arxiv.org/pdf/1606.03899#page=8), [§5.2](https://arxiv.org/pdf/1606.03899#page=13), [Figure 3](https://arxiv.org/pdf/1606.03899#page=25)를 따른다. ex2의 Market과 Pseudoinverse를 직접 사용하므로 ex2를 먼저 실행할 필요가 없다.

hedging 폴더에서 GCC 13, Eigen 3, Python 3 및 Matplotlib으로 실행한다.

~~~sh
g++ -std=c++20 -I/usr/include/eigen3 main.cpp -o /tmp/filipovic_hedge
/tmp/filipovic_hedge
python3 plot.py
~~~

## 가치와 제약 벡터 민감도

단위 원금의 고정금리 지급 스왑 가치는 다음과 같다.

$$V(c,g^*)=c^\top g^*=g^*(0)-g^*(U_{13})-K\sum_{j=1}^{13}\delta_j g^*(U_j).$$

표 2에는 13년물 호가가 없으므로 최초 가치가 0이 되는 K를 구해 고정했다. 날짜와 연수 계산은 ex2를 따른다. 수취 스왑은 위 현금흐름의 부호를 뒤집고 각 만기의 표 2 금리를 사용한다.

$B=CAC^\top$라 두면 C를 고정했을 때 다음 식이 성립한다.

$$\frac{\partial g^*(t)}{\partial p_i}=e_i^\top B^{-1}C\phi(t),\qquad
\frac{\partial V}{\partial p_i}=\sum_k c_k\frac{\partial g^*(x_k)}{\partial p_i}.$$

PriceGradient는 Cholesky 분해로 이 식을 계산한다. results/dg_dp.csv는 40개 시점 × 18개 제약의 편미분이고 results/dV_dp.csv는 지급 스왑의 편미분이다. 첫 제약 p0은 원점 정규화로 실제 거래 대상에서 제외한다. 표 2 금리와 선물 가격은 C에 들어가므로 p 편미분을 시장 호가 민감도로 해석할 수 없다.

## Figure 3의 헤지

0부터 U30까지 120등분한 121개 지점에서 삼각형 선도금리 충격을 준다. ACT/365F 기준으로 간격은 약 0.25년이다. 양 끝은 반쪽 삼각형이다.

$$D_jV=-\sum_k c_k g^*(x_k)\int_0^{x_k}s_j(u)\,du.$$

지급 스왑의 민감도 벡터를 b, 수취 스왑 9개의 민감도 열을 모은 행렬을 H로 두고 QR 분해로 $\min_w\|b+Hw\|_2$를 푼다. results/exposures.csv는 충격 크기에 대한 헤지 전후 미분값이다. 잔여 노름 비율은 이 충격 집합에 한정된다.

results/hedge.csv와 results/hedge.png는 지급 스왑 원금 대비 각 계약의 명목원금 비율이다. 합계를 100%로 조정하지 않는다. 양수는 고정금리 수취, 음수는 지급이다.
