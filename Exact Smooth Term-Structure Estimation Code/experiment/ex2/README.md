# Example 5.2 · USD LIBOR single curve

[원문 §3 및 §5.2](https://arxiv.org/pdf/1606.03899#page=11)의 Table 2를 사용한다. ex2에서 실행한다. GCC 13, Eigen 3, Python 3, NumPy, Matplotlib 환경에서 확인했다.

```sh
g++ -std=c++20 -I/usr/include/eigen3 main.cpp -o /tmp/filipovic_ex2
/tmp/filipovic_ex2
python3 plot.py
```

## 날짜와 단위

- 관측일은 2012-10-01, 시간 원점은 T+2인 2012-10-03이다. 표에 없는 T0는 직전 분기 IMM일인 2012-12-19로 가정했다. §5.2 도입부의 7개 표기와 달리 표와 반복식에 있는 선물 5개를 사용한다.
- LIBOR와 선물은 ACT/360, 시간축과 연간 고정금리 지급액은 ACT/365F를 가정한다. 표에 없는 U일은 매년 10월 3일에서 주말만 다음 월요일로 이월한다. 별도 공휴일은 반영하지 않았다.
- 결과 CSV 금리는 소수다. 선물 가격 P는 F = 1 − P/100으로 변환하고 볼록성 조정을 생략한다.

## 계산 순서

1. traditional bootstrap/market.hpp에서 표를 읽는다. bootstrap.hpp에서 S2와 S3 사이의 단리 현물금리를 선형 보간해 T0를 구하고 g(Ti) = g(Ti−1)/(1 + δF)로 전진한다.
2. T3와 T4의 할인계수를 단리 현물금리로 환산해 U1에서 선형 보간한다. R1 = (1/g(U1) − 1)/δ_fixed로 계산한다. 누락된 스왑 금리는 실제 만기일 간격으로 선형 보간한 뒤 누적 고정 지급액으로 할인계수를 순차 계산한다.
3. 절점 사이의 연속복리 수익률 y를 선형 보간한다. 첫 만기 전에는 첫 수익률을 유지한다. g = exp(−ty), f = y + ty′이다. 절점은 우미분, 마지막은 좌미분을 사용한다.
4. Pseudo inverse/pseudoinverse.hpp는 관측 호가만으로 C와 p를 구성한다. h = min(t,u)에 대해 φᵤ(t) = 1 − h³/6 + tu(1 + h/2), Aᵢⱼ = φₓᵢ(xⱼ)이다. (CACᵀ)λ = p를 Cholesky 분해로 풀고 z = Cᵀλ, g* = Σ zᵢφₓᵢ를 계산한다. f = −g*′/g*이다. 두 방법 모두 논문 각주 6의 유한차분 대신 해석적 미분을 사용한다.

## results

- C.csv (18×40), p.csv (18×1), A.csv (40×40)는 헤더가 없다. C와 p의 행은 원점 제약 후 Table 2 순서다. C의 열 및 A의 양 축은 nodes.csv 순서다.
- nodes.csv는 날짜별 두 할인계수, z, 부트스트랩 중간 금리를 담는다. curves.csv는 일별 곡선이며 comparison.png는 전체와 첫 1년을 비교한다.
