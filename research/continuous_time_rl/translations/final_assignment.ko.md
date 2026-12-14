# 기말과제 · IEF–TLT 헤징의 연속시간 강화학습

**Hull–White 모형을 이용한 IEF–TLT 연속시간 헤징 문제의 확장**

고급금융수학 기말과제

[English version](final_assignment.en.md)

중간과제의 비용 최소화 문제를 보상 최대화 문제로 변환하고, 엔트로피 정규화 탐색 제어와 마팅게일 특성화를 이용해 액터–크리틱 알고리즘을 구성한다. 중간과제에서 $q$로 표기한 TLT 보유량을 여기서는 $x$로 표기하고, $q$는 강화학습의 소문자 $q$-함수에 사용한다.

## 1. 원래의 확률제어 문제

### 1.1. 상태 과정과 제어 과정

$$
X_t=(r_t,x_t)^\top,\qquad u_t=\frac{dx_t}{dt}.
$$

$r$은 단기금리, $x$는 IEF 1주당 TLT 보유 주식 수, $u$는 연 단위로 표시한 TLT 거래율이다. $x$가 음수이면 TLT 공매도 포지션이다.

### 1.2. 제어된 상태의 동학

위험중립측도에서 Hull–White 단기금리는 다음 동학을 따른다.

$$
dr_t=(\theta(t)-ar_t)\,dt+\sigma\,dW_t^{\mathbb Q}.
$$

헤징 목적함수는 실제확률측도에서 평가하므로 제어된 상태의 동학을 다음과 같이 둔다.

$$
dr_t=\mu^{\mathbb P}(t,r_t)\,dt+\sigma\,dW_t^{\mathbb P},
\qquad dx_t=u_t\,dt.
$$

등가측도로 바꾸면 변동성은 유지되고 드리프트는 달라질 수 있다.

### 1.3. 보상함수와 가치함수

기존 구간 비용과 만기 비용의 부호를 바꾸어 보상을 정의한다.

$$
R(x,u)=-\gamma\sigma^2(\beta_L+x\beta_H)^2-\lambda u^2,
\qquad h(x)=-\eta x^2.
$$

원래 확률제어 문제의 가치함수는 다음과 같다.

$$
J^0(t,r,x)=\sup_{u\in\mathcal U}\mathbb E^{\mathbb P}_{t,r,x}
\left[\int_t^T R(x_s,u_s)\,ds+h(x_T)\right].
$$

허용 제어는 점진적으로 가측이며 $\mathbb E^{\mathbb P}[\int_t^T u_s^2\,ds]<\infty$를 만족한다. 중간과제의 최소비용 가치함수 $V$와는 $J^0=-V$의 관계가 성립한다.

## 2. 탐색적 정식화

### 2.1. 탐색적 상태 동학

각 시간과 상태에서 확률밀도 $\pi$를 선택하고 행동 $u_t\sim\pi(\cdot\mid t,r_t,x_t)$를 추출한다. 탐색적 동학은 제어에 따른 드리프트를 정책에 대해 평균하여 정의한다.

$$
dr_t^\pi=\mu^{\mathbb P}(t,r_t^\pi)\,dt+\sigma\,dW_t^{\mathbb P},
\qquad
dx_t^\pi=\left(\int_{\mathbb R}u\pi(u\mid t,r_t^\pi,x_t^\pi)\,du\right)dt.
$$

확산계수는 제어에 의존하지 않는다. 이 식은 완화 상태 과정의 동학을 나타낸다. 학습에서는 실제로 추출한 행동으로 표본 경로를 생성한다.

### 2.2. 탐색적 가치함수

$\kappa>0$은 탐색을 조절하는 엔트로피 모수이다. 정책의 미분 엔트로피는 $\mathcal H(\pi)=-\int_{\mathbb R}\pi(u)\log\pi(u)\,du$이다. 주어진 정책의 가치함수와 최적 가치함수는 다음과 같다.

$$
\begin{aligned}
\widetilde R^\pi(t,r,x)&=\int_{\mathbb R}
  [R(x,u)-\kappa\log\pi(u\mid t,r,x)]\,\pi(u\mid t,r,x)\,du,\\
J^\pi(t,r,x)&=\mathbb E^{\mathbb P}_{t,r,x}
  \left[\int_t^T\widetilde R^\pi(s,r_s^\pi,x_s^\pi)\,ds+h(x_T^\pi)\right],\\
J^*(t,r,x)&=\sup_{\pi\in\Pi}J^\pi(t,r,x).
\end{aligned}
$$

$\Pi$는 전체 지지집합, 모멘트, 정칙성에 관한 적절한 조건을 만족하는 허용 확률적 정책의 집합이다.

### 2.3. 탐색적 HJB 방정식

$\mathcal L_r^{\mathbb P}J=\mu^{\mathbb P}(t,r)J_r+\tfrac12\sigma^2J_{rr}$로 정의한다. 탐색적 HJB 방정식은 다음과 같다.

$$
\begin{aligned}
0&=J_t^*+\mathcal L_r^{\mathbb P}J^*-\gamma\sigma^2(\beta_L+x\beta_H)^2
  +\sup_\pi\int_{\mathbb R}[uJ_x^*-\lambda u^2-\kappa\log\pi(u)]\,\pi(u)\,du,\\
J^*(T,r,x)&=-\eta x^2.
\end{aligned}
$$

엔트로피 항은 탐색의 정도를 조절한다. 이 HJB 방정식에서는 확률분포를 대상으로 최적화한다.

### 2.4. 최적 확률적 정책

탐색적 HJB에서 정책을 최적화하면 다음 깁스 밀도를 얻는다.

$$
\pi^*(u\mid t,r,x)=
\frac{\exp((uJ_x^*-\lambda u^2)/\kappa)}
{\int_{\mathbb R}\exp((vJ_x^*-\lambda v^2)/\kappa)\,dv}.
$$

완전제곱식을 만들면 $uJ_x^*-\lambda u^2=-\lambda(u-J_x^*/(2\lambda))^2+(J_x^*)^2/(4\lambda)$이다. 따라서 최적 정책은 가우시안 분포를 따른다.

$$
\pi^*(\cdot\mid t,r,x)=\mathcal N\left(\frac{J_x^*}{2\lambda},\frac{\kappa}{2\lambda}\right).
$$

가우시안 적분을 계산해 HJB에 대입하면 다음 식을 얻는다.

$$
0=J_t^*+\mathcal L_r^{\mathbb P}J^*-\gamma\sigma^2(\beta_L+x\beta_H)^2
 +\frac{(J_x^*)^2}{4\lambda}+\frac{\kappa}{2}\log\left(\frac{\pi\kappa}{\lambda}\right).
$$

### 2.5. 원래 확률제어 문제와의 관계

중간과제에서는 각 재계산 구간의 단기금리 민감도와 변동성을 고정하므로 가치함수가 $r$에 의존하지 않는다. 최소비용 가치함수는 $V(t,x)=A(t)x^2+B(t)x+C(t)$이다. 탐색적 가치함수는 이 값의 부호를 바꾸고 상태와 무관한 엔트로피 항을 더해 얻는다.

$$
\begin{aligned}
J^*(t,x)&=-A(t)x^2-B(t)x-C(t)+\frac{\kappa}{2}
       \log\left(\frac{\pi\kappa}{\lambda}\right)(T-t),\\
\pi^*(\cdot\mid t,x)&=\mathcal N\left(-\frac{2A(t)x+B(t)}{2\lambda},\frac{\kappa}{2\lambda}\right).
\end{aligned}
$$

정책의 평균은 원래 HJB의 최적 제어와 일치하고, $\kappa$는 탐색 분산을 결정한다. $\kappa$가 0으로 수렴하면 정책은 결정론적 최적 제어에 집중된다.

![기존 최적 제어를 중심으로 하는 두 가우시안 밀도. 카파가 낮을수록 밀도가 더 좁고 높다.](exploration.svg)

*그림 1. 탐색 분산 개념도. 파란색은 낮은 $\kappa$, 주황색은 높은 $\kappa$를 나타내며, 점선은 두 분포의 공통 평균을 표시한다.*

## 3. 마팅게일 특성화

### 3.1. 최적 소문자 $q$-함수

Jia와 Zhou(2023)를 따라 주어진 정책의 연속시간 소문자 $q$-함수를 다음과 같이 정의한다.

$$
q^\pi(t,r,x,u)=J_t^\pi+\mathcal L_r^{\mathbb P}J^\pi+uJ_x^\pi+R(x,u).
$$

최적 정책에서는 다음 식이 성립한다.

$$
q^*(t,r,x,u)=J_t^*+\mu^{\mathbb P}(t,r)J_r^*
 +\tfrac12\sigma^2J_{rr}^*+uJ_x^*-\gamma\sigma^2(\beta_L+x\beta_H)^2-\lambda u^2.
$$

탐색적 HJB를 이용해 정리하면 다음과 같다.

$$
q^*(t,r,x,u)=-\lambda\left(u-\frac{J_x^*}{2\lambda}\right)^2
 -\frac{\kappa}{2}\log\left(\frac{\pi\kappa}{\lambda}\right).
$$

### 3.2. 공동 마팅게일 특성화

적절한 정칙성, 전체 지지집합, 적분가능성 조건 아래 다음 세 조건이 최적 가치함수와 최적 $q$-함수를 공동으로 특성화한다(Jia와 Zhou, 2023).

1. **만기 조건.** $\widehat J(T,r,x)=-\eta x^2$.
2. **정규화 조건.** $\int_{\mathbb R}\exp(\widehat q(t,r,x,u)/\kappa)\,du=1$.
3. **마팅게일 조건.** 모든 초기 상태에 대해 전체 지지집합을 갖는 행동 정책이 생성한 경로와 행동을 따라 다음 과정이 마팅게일이어야 한다.

$$
M_s=\widehat J(s,r_s^\pi,x_s^\pi)
    +\int_t^s[R(x_v^\pi,u_v^\pi)-\widehat q(v,r_v^\pi,x_v^\pi,u_v^\pi)]\,dv.
$$

이 조건들로부터 $\widehat J=J^*$ 및 $\widehat q=q^*$를 얻는다. 최적 정책은 $\pi^*(u\mid t,r,x)=\exp(q^*(t,r,x,u)/\kappa)$로 복원된다.

### 3.3. 검증

표본 경로에 이토 공식을 적용하면 다음과 같다.

$$
dJ^*(t,r_t,x_t)
  =[J_t^*+\mathcal L_r^{\mathbb P}J^*+u_tJ_x^*]\,dt+\sigma J_r^*\,dW_t^{\mathbb P}.
$$

정의에 따라 대괄호 안의 드리프트는 $q^*(t,r_t,x_t,u_t)-R(x_t,u_t)$와 같다. 따라서 다음 식이 성립한다.

$$
dM_t=dJ^*+(R-q^*)\,dt=\sigma J_r^*\,dW_t^{\mathbb P}.
$$

적분가능성 조건 아래 $M$은 마팅게일이다. 계수를 고정하면 가치함수는 $r$에 의존하지 않으므로 $J_r^*=0$이고 $M$은 상수 과정이다.

## 4. 액터–크리틱 알고리즘

공동 마팅게일 특성화를 바탕으로 에피소드에서 최적 가치함수와 정책을 함께 학습한다.

### 4.1. 크리틱

2.5절의 이차함수 구조에 따라 크리틱과 만기 조건을 다음과 같이 둔다.

$$
J_\phi(t,x)=a_\phi(t)x^2+b_\phi(t)x+c_\phi(t),\qquad
a_\phi(T)=-\eta,\quad b_\phi(T)=c_\phi(T)=0.
$$

### 4.2. 액터

$$
\pi_\psi(\cdot\mid t,x)=\mathcal N\left(m_\psi(t,x),\frac{\kappa}{2\lambda}\right),
\qquad m_\psi(t,x)=p_\psi(t)x+b_\psi(t).
$$

계수함수는 정규화한 잔여시간의 연속 구간별 일차함수이다. 액터는 5.1절에 제시한 각 절점의 함수값을 학습한다. 이에 대응하는 $q$-함수는 다음과 같다.

$$
q_\psi(t,x,u)=-\lambda(u-m_\psi(t,x))^2-\frac{\kappa}{2}\log\left(\frac{\pi\kappa}{\lambda}\right).
$$

이 모수화에서는 $\int_{\mathbb R}\exp(q_\psi(t,x,u)/\kappa)\,du=1$이 자동으로 성립한다.

### 4.3. 마팅게일 잔차

$t$부터 $T$까지의 에피소드를 $N$단계로 이산화한다.

$$
\begin{aligned}
t_k&=t+k\Delta t,\qquad \Delta t=(T-t)/N,\qquad k=0,\dots,N,\\
u_k&\sim\pi_\psi(\cdot\mid t_k,x_k),\qquad x_{k+1}=x_k+u_k\Delta t,\\
R_k&=-\gamma\sigma^2(\beta_L+x_k\beta_H)^2-\lambda u_k^2.
\end{aligned}
$$

에피소드의 마팅게일 잔차는 다음과 같다.

$$
G_k=-\eta x_N^2-J_\phi(t_k,x_k)+\sum_{i=k}^{N-1}[R_i-q_\psi(t_i,x_i,u_i)]\,\Delta t.
$$

정확한 가치함수와 $q$-함수를 대입하면 연속시간 극한에서 $\mathbb E[G_k\mid\mathcal F_{t_k}]=0$이 성립한다.

### 4.4. 모수 갱신

에피소드의 손실을 $\mathcal L(\phi,\psi)=\tfrac12\sum_{k=0}^{N-1}G_k^2\Delta t$로 정의한다. 기울기 갱신식은 다음과 같다.

$$
\begin{aligned}
\phi&\leftarrow\phi+\alpha_\phi\sum_{k=0}^{N-1}G_k\nabla_\phi J_\phi(t_k,x_k)\Delta t,\\
\psi&\leftarrow\psi+\alpha_\psi\sum_{k=0}^{N-1}G_k
      \left[\sum_{i=k}^{N-1}\nabla_\psi q_\psi(t_i,x_i,u_i)\Delta t\right]\Delta t,\\
\nabla_\psi q_\psi&=2\lambda(u-m_\psi)\nabla_\psi m_\psi.
\end{aligned}
$$

손실을 미분할 때 각 에피소드에서 수집한 경로를 고정한다. 액터는 학습된 $q$-함수에 대응하는 깁스 정책으로 갱신된다.

### 4.5. 전체 알고리즘

1. $\phi$, $\psi$, 학습률, 시간 간격을 초기화한다.
2. 현재 액터에서 행동을 추출하고 다음 상태와 보상을 관측한다.
3. 에피소드가 끝나면 각 시점의 $G_k$를 계산한다.
4. 위 기울기 갱신식으로 크리틱과 액터를 갱신한다.
5. 새 정책으로 다음 에피소드를 생성하고 수렴 기준이나 학습 횟수에 도달할 때까지 반복한다.

## 5. 모수화와 수치 구현

### 5.1. 모수 모형

선형–이차 구조에 따라 가치함수는 $x$의 이차함수, 정책 평균은 $x$의 아핀함수로 둔다. 수치 안정성을 위해 다음 정규화 변수를 사용한다.

$$
\begin{aligned}
x_*&=-\beta_L/\beta_H,\quad X=0.5,\quad
\tau=\frac{\sqrt{\lambda/\gamma}}{\sigma|\beta_H|},\\
y&=(x-x_*)/X,\quad s=(T-t)/\tau,\quad C=\lambda X^2/\tau.
\end{aligned}
$$

크리틱, 정책 및 $q$-함수는 다음과 같다.

$$
\begin{aligned}
J_\phi(t,x)&=-\eta x^2+(T-t)d_\kappa+C\min(1,s)[A(s)y^2+B(s)y+D(s)],\\
m_\psi(t,x)&=\frac{X}{\tau}[P(s)y+L(s)],\qquad
\pi_\psi=\mathcal N\left(m_\psi(t,x),\frac{\kappa}{2\lambda}\right),\\
q_\psi(t,x,u)&=-\lambda(u-m_\psi(t,x))^2-d_\kappa,\qquad
d_\kappa=\frac{\kappa}{2}\log\left(\frac{\pi\kappa}{\lambda}\right).
\end{aligned}
$$

$A,B,D,P,L$은 $s$의 연속 구간별 일차함수이다. $0,0.25,0.5,0.75,1,1.5,2,3,4,6,9,13,20$ 중 학습 구간에 속하는 절점과 구간 끝점을 사용한다. 각 절점의 함수값을 학습한다. 크리틱의 $\min(1,s)$ 항은 만기 조건을 보장한다.

### 5.2. 수치 구현

각 실행일 직전에 얻은 추정 모수를 고정하고 4.3절의 마팅게일 잔차를 계산한다. 절점 모수는 0으로 초기화하고, 정규화 잔차 $G/C$의 제곱손실을 Adam으로 최소화한다.

$\gamma=1$, $\lambda=2.1246821\times10^{-6}$, $\kappa=2\times10^{-6}$으로 설정한다. 시간 간격은 $\Delta t=1/1008$년(거래일당 4단계)이다. 3개 시드로 실험하고, 각 실행에서 5,000회 갱신하며 갱신당 48개 에피소드를 사용한다. 액터와 크리틱의 초기 학습률은 각각 0.025, 0.015이다. 학습에서는 부호가 반대인 가우시안 혁신을 짝지어 사용한다.

### 5.3. 연속시간 HJB와의 비교

최소비용 HJB 해와 액터–크리틱으로 학습한 가우시안 정책을 비교한다. HJB의 최적 거래율과 가우시안 정책 평균의 오차로 정책 정확도를 평가한다. 확률적으로 실행할 때는 가우시안 분포에서 행동을 추출한다.

$$
u^*_{\mathrm{HJB}}(t,x)=-\frac{2A(t)x+B(t)}{2\lambda},
\qquad u_{\mathrm{RL}}\sim\mathcal N\left(m_\psi(t,x),\frac{\kappa}{2\lambda}\right).
$$

**검증 결과.** 학습에 사용하지 않은 초기 재고 6개에서 잔차 RMSE를 구해 3개 시드에 대해 평균했다. 마지막 구간은 $\eta=4.424\times10^{-5}$, 앞의 두 구간은 $\eta=0$이다.

| 실행일 | $\beta_L$ | $\beta_H$ | $\sigma$ | 거래일 수 | 잔차 RMSE |
| --- | ---: | ---: | ---: | ---: | ---: |
| 2022-03-31 | −6.351 | −13.772 | 0.005334 | 63 | $3.26\times10^{-9}$ |
| 2024-05-31 | −5.081 | −7.928 | 0.001691 | 63 | $3.06\times10^{-9}$ |
| 2025-11-28 | −5.485 | −7.932 | 0.003826 | 22 | $3.79\times10^{-8}$ |

2022-03-31 구간의 시드 1729에서 HJB 대비 상대 정책 RMSE는 5.97%, 엔트로피 보정 후 가치함수 RMSE는 $8.03\times10^{-7}$이었다. 학습을 20,000회 갱신으로 늘리면 상대 정책 RMSE는 3개 시드에서 2.81–2.85%로 감소했다.

**실제 시장 데이터 적용.** 2025-12-23부터 2025-12-30까지 마지막 5거래일에 연속시간 HJB 피드백과 RL 가우시안 정책을 각각 실행했다. 거래비용 2 bp와 최종 청산을 포함했다. RL 가우시안 수치는 실행 경로 250개의 평균이며, 경험적 95% 구간은 11.93–13.09 bp이다.

| 전략 | 누적 순손익 (bp) |
| --- | ---: |
| 연속시간 HJB | 12.597 |
| RL 가우시안 | 12.482 |

액터–크리틱은 HJB의 최적 정책과 가치함수를 근사했다.

## 참고문헌

1. Jia, Y., and Zhou, X. Y. (2023). [q-Learning in Continuous Time](https://www.jmlr.org/papers/v24/22-0755.html). *Journal of Machine Learning Research*, 24(161), 1–61.
2. Hull, J., and White, A. (1990). Pricing interest-rate-derivative securities. *Review of Financial Studies*, 3(4), 573–592.
3. 저자의 중간과제 (2026). *Hull–White 모형을 이용한 IEF–TLT 연속시간 헤징: Smoothing Spline과 Nelson–Siegel–Svensson 비교*. 고급금융수학.
