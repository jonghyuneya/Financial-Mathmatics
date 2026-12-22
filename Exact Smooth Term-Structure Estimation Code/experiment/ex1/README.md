# UK gilts · Figure 1

[논문 §5.1](https://arxiv.org/pdf/1606.03899#page=10)의 Table 1 국채 9종에 [식 (7)](https://arxiv.org/pdf/1606.03899#page=7)과 [식 (8)](https://arxiv.org/pdf/1606.03899#page=9)을 적용한다. ex1에서 GCC 13, Eigen 3, Python 3, NumPy, Matplotlib으로 실행한다.

~~~sh
g++ -std=c++20 -Wall -Wextra -I/usr/include/eigen3 main.cpp -o /tmp/filipovic_ex1
/tmp/filipovic_ex1
python3 plot.py
~~~

1996-09-04부터 ACT/365F로 시간을 잰다. 다음 쿠폰일부터 6개월 간격으로 달력상 지급일을 만들고 영업일 조정은 생략한다. 액면 100 기준 연 쿠폰액의 절반을 지급하고 만기에 100을 더한다. 원점과 104개 지급일 순으로 C의 열을 구성한다. 첫 행은 g(0)=1, 이후는 채권 번호순이다.

- original은 원래 dirty price를 사용한다.
- optimal은 중간가의 ±0.25% 범위에서 $p^\top(CAC^\top)^{-1}p$를 최소화한다. 채권 가격만 한 번에 하나씩 최적화하고 구간 경계를 고려한 일차 최적성 조건을 확인한다.
- original_fixed와 optimal_fixed는 각각 같은 가격 정책에 $\psi(x)=x$를 추가한다. C는 마지막 대각 원소 1로 확장한다. A의 마지막 열과 행에는 시점 벡터를 넣고 마지막 대각 원소는 1이다. p의 마지막 값은 $g'(0)=-0.055$로 고정한다. optimal_fixed에서는 확장된 행렬로 가격을 다시 최적화한다.

각 경우 $z=C^\top(CAC^\top)^{-1}p$로 구한다. results 아래 경우별 C, A, p, z 파일은 헤더가 없다. nodes.csv에는 실제 시점만 기록하므로 고정 조건의 마지막 계수는 z.csv에서 확인한다. prices.csv에는 가격 경계와 두 최적가격, curves.csv에는 일별 할인계수, 연속복리 수익률, 순간선도금리가 있다. 금리는 CSV에서 소수, comparison.png에서는 %이다. discount.png는 할인계수를 비교한다.

comparison.png는 논문 Figure 1 순서로 네 경우의 수익률과 순간선도금리를 보여 준다. 마지막 국채 만기 이후는 외삽하지 않았다. discount.png와 forward.png는 네 곡선을 겹쳐 그리고 하단에 (a) 대비 차이를 각각 할인계수 차이 × 10,000과 bp로 표시한다.
