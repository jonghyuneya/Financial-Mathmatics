# Example 5.3 · EUR multi-curve

[논문 §5.3](https://arxiv.org/pdf/1606.03899#page=13)과 [Figure 4](https://arxiv.org/pdf/1606.03899#page=26)를 따른다. ex3에서 다음 순서로 실행한다. GCC 13, Eigen 3, Python 3, NumPy, Matplotlib을 사용했다.

~~~sh
g++ -std=c++20 -I/usr/include/eigen3 main.cpp -o /tmp/filipovic_ex3
/tmp/filipovic_ex3
python3 plot.py
~~~

## 입력과 시간축

Pseudo inverse/market.hpp가 ../../data/table3_eur_multi_curve.csv의 퍼센트와 bp를 소수로 변환한다. 공란은 제약에서 제외한다. 실제 지급일이 없어 월 단위 시간과 연수 비율은 $t_i=i/12$, O/N은 1/365년으로 가정했다. 별도 영업일 조정은 없다. 표 3의 마지막 베이시스는 캡션과 일부 본문에 1M–6M으로 나오지만 열 제목과 15쪽의 추정 설명에 따라 1M–3M으로 사용했다.

## 추정 순서

Pseudo inverse/pseudoinverse.hpp에서 네 번 모두 $A_{ij}=\phi_{x_i}(x_j)$, $z=C^\top(CAC^\top)^{-1}p$, $f^*(t)=\phi(t)^\top z$를 적용한다. 역행렬 곱은 Cholesky 분해로 푼다.

1. OIS는 원점, O/N, 1·3·6·9개월과 연간 30개 시점에서 추정한다. 첫 행은 $g(0)=1$이다. 1년 미만은 만기에 한 번, 이후는 매년 고정금리를 지급하고 마지막 지급일에 원금 1을 더한다. p의 모든 원소는 1이다.
2. Euribor의 각 첫 행은 $F_k(t_k)$를 표의 현물금리로 고정한다. 이후 각 행은 해당 만기까지 k개월마다 $w_{k,i}=(k/12)g(t_i)$를 채운다. $P_k(X)=\sum_{i=k,2k,\dots}^{12n}w_{k,i}X(t_i)$로 쓰면 n년물의 우변은 다음과 같다.

| 미지 곡선 | p의 해당 원소 | C 크기 |
|---|---|---|
| F6 | $K P_{12}(1)$ | 17 × 60 |
| F3 | $P_6(F_6)-S_{36}P_3(1)$ | 15 × 120 |
| F1 | $P_3(F_3)-S_{13}P_1(1)$ | 15 × 360 |

## 출력

results/OIS, F6, F3, F1 각각의 C.csv, A.csv, p.csv에는 헤더가 없다. 제약은 첫 행 이후 만기순이며 C의 열과 A의 두 축은 nodes.csv의 시점 순서다. nodes.csv에는 시점, 추정값, 계수 z가 있다.

results/curves.csv에는 할인계수, 연속복리 수익률, 순간선도금리 및 Euribor 선도금리를 기록한다. $y(t)=-\log(g(t))/t$, $f(t)=-g'(t)/g(t)$이며 $y(0)=f(0)$이다. $F_k(t)$는 t에서 종료되는 k개월 구간의 단리 선도금리다. 첫 구간 종료 전은 비워 둔다. results/comparison.png는 금리를 %로 표시한다.

comparison.png는 Figure 4처럼 OIS 수익률과 순간선도금리, Euribor 기간별 선도금리를 두 패널로 표시한다. discount.png는 OIS 할인계수, forward.png는 OIS 순간선도금리와 Euribor 선도금리를 보여 준다.
