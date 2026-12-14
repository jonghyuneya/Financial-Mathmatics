# Final Assignment — Continuous-Time Reinforcement Learning for IEF–TLT Hedging

**Extending the Hull–White continuous-time IEF–TLT hedging problem**

Advanced Financial Mathematics · Final Assignment

[한국어판](final_assignment.ko.md)

This report converts the midterm cost-minimization problem into a reward-maximization problem and develops an actor–critic algorithm using entropy-regularized exploratory control and a martingale characterization. The TLT inventory previously denoted by $q$ is now denoted by $x$, reserving $q$ for the little $q$-function.

## 1. Original stochastic control problem

### 1.1. State and control processes

$$
X_t=(r_t,x_t)^\top,\qquad u_t=\frac{dx_t}{dt}.
$$

Here $r$ is the short rate, $x$ is the number of shares of TLT held per share of IEF, and $u$ is the annualized TLT trading rate. A negative $x$ represents a short TLT position.

### 1.2. Controlled state dynamics

Under the risk-neutral measure, the Hull–White short rate follows

$$
dr_t=(\theta(t)-ar_t)\,dt+\sigma\,dW_t^{\mathbb Q}.
$$

The hedging objective is evaluated under the physical measure, so the controlled dynamics are

$$
dr_t=\mu^{\mathbb P}(t,r_t)\,dt+\sigma\,dW_t^{\mathbb P},
\qquad dx_t=u_t\,dt.
$$

An equivalent change of measure preserves volatility and may change the drift.

### 1.3. Reward and value functions

The reward is the negative of the original running and terminal costs:

$$
R(x,u)=-\gamma\sigma^2(\beta_L+x\beta_H)^2-\lambda u^2,
\qquad h(x)=-\eta x^2.
$$

The value of the original stochastic control problem is

$$
J^0(t,r,x)=\sup_{u\in\mathcal U}\mathbb E^{\mathbb P}_{t,r,x}
\left[\int_t^T R(x_s,u_s)\,ds+h(x_T)\right].
$$

An admissible control is progressively measurable and satisfies
$\mathbb E^{\mathbb P}[\int_t^T u_s^2\,ds]<\infty$.
For the midterm minimum-cost value $V$, we have $J^0=-V$.

## 2. Exploratory formulation

### 2.1. Exploratory state dynamics

At each time and state we choose a probability density $\pi$ and draw the action $u_t\sim\pi(\cdot\mid t,r_t,x_t)$. The exploratory dynamics average the controlled drift under the policy:

$$
dr_t^\pi=\mu^{\mathbb P}(t,r_t^\pi)\,dt+\sigma\,dW_t^{\mathbb P},
\qquad
dx_t^\pi=\left(\int_{\mathbb R}u\pi(u\mid t,r_t^\pi,x_t^\pi)\,du\right)dt.
$$

The diffusion coefficient is independent of the control. These equations describe the relaxed state process. During training, sample paths are generated using sampled actions.

### 2.2. Exploratory value function

Let $\kappa>0$ be the entropy parameter. The policy's differential entropy is $\mathcal H(\pi)=-\int_{\mathbb R}\pi(u)\log\pi(u)\,du$. The policy value and the optimal value are

$$
\begin{aligned}
\widetilde R^\pi(t,r,x)&=\int_{\mathbb R}
  [R(x,u)-\kappa\log\pi(u\mid t,r,x)]\,\pi(u\mid t,r,x)\,du,\\
J^\pi(t,r,x)&=\mathbb E^{\mathbb P}_{t,r,x}
  \left[\int_t^T\widetilde R^\pi(s,r_s^\pi,x_s^\pi)\,ds+h(x_T^\pi)\right],\\
J^*(t,r,x)&=\sup_{\pi\in\Pi}J^\pi(t,r,x).
\end{aligned}
$$

Here $\Pi$ consists of admissible stochastic policies satisfying appropriate full-support, moment, and regularity conditions.

### 2.3. Exploratory HJB equation

Define $\mathcal L_r^{\mathbb P}J=\mu^{\mathbb P}(t,r)J_r+\tfrac12\sigma^2J_{rr}$.
The exploratory HJB equation is

$$
\begin{aligned}
0&=J_t^*+\mathcal L_r^{\mathbb P}J^*-\gamma\sigma^2(\beta_L+x\beta_H)^2
  +\sup_\pi\int_{\mathbb R}[uJ_x^*-\lambda u^2-\kappa\log\pi(u)]\,\pi(u)\,du,\\
J^*(T,r,x)&=-\eta x^2.
\end{aligned}
$$

The entropy term controls exploration. The HJB now optimizes over probability distributions.

### 2.4. Optimal stochastic policy

Optimizing the policy in the exploratory HJB gives the Gibbs density

$$
\pi^*(u\mid t,r,x)=
\frac{\exp((uJ_x^*-\lambda u^2)/\kappa)}
{\int_{\mathbb R}\exp((vJ_x^*-\lambda v^2)/\kappa)\,dv}.
$$

Completing the square gives
$uJ_x^*-\lambda u^2=-\lambda(u-J_x^*/(2\lambda))^2+(J_x^*)^2/(4\lambda)$.
The optimal policy is therefore Gaussian:

$$
\pi^*(\cdot\mid t,r,x)=\mathcal N\left(\frac{J_x^*}{2\lambda},\frac{\kappa}{2\lambda}\right).
$$

Evaluating the Gaussian integral gives

$$
0=J_t^*+\mathcal L_r^{\mathbb P}J^*-\gamma\sigma^2(\beta_L+x\beta_H)^2
 +\frac{(J_x^*)^2}{4\lambda}+\frac{\kappa}{2}\log\left(\frac{\pi\kappa}{\lambda}\right).
$$

### 2.5. Relationship to the original problem

The midterm project freezes short-rate sensitivities and volatility within each recalculation interval, so the value is independent of $r$. Its minimum-cost value is $V(t,x)=A(t)x^2+B(t)x+C(t)$. The exploratory value adds a state-independent entropy term to the negative of that value:

$$
\begin{aligned}
J^*(t,x)&=-A(t)x^2-B(t)x-C(t)+\frac{\kappa}{2}
       \log\left(\frac{\pi\kappa}{\lambda}\right)(T-t),\\
\pi^*(\cdot\mid t,x)&=\mathcal N\left(-\frac{2A(t)x+B(t)}{2\lambda},\frac{\kappa}{2\lambda}\right).
\end{aligned}
$$

The mean equals the original HJB optimal control, while $\kappa$ determines the exploration variance. As $\kappa$ tends to zero, the policy concentrates at the deterministic optimal control.

![Two Gaussian densities centered on the original optimal control. The curve for lower kappa is narrower and taller.](exploration.svg)

*Figure 1. Conceptual illustration. Blue denotes lower $\kappa$, orange denotes higher $\kappa$, and the dashed line marks the shared mean.*

## 3. Martingale characterization

### 3.1. Optimal little $q$-function

Following Jia and Zhou (2023), for a given policy define the continuous-time little $q$-function by

$$
q^\pi(t,r,x,u)=J_t^\pi+\mathcal L_r^{\mathbb P}J^\pi+uJ_x^\pi+R(x,u).
$$

At the optimum it is

$$
q^*(t,r,x,u)=J_t^*+\mu^{\mathbb P}(t,r)J_r^*
 +\tfrac12\sigma^2J_{rr}^*+uJ_x^*-\gamma\sigma^2(\beta_L+x\beta_H)^2-\lambda u^2.
$$

The exploratory HJB yields

$$
q^*(t,r,x,u)=-\lambda\left(u-\frac{J_x^*}{2\lambda}\right)^2
 -\frac{\kappa}{2}\log\left(\frac{\pi\kappa}{\lambda}\right).
$$

### 3.2. Joint martingale characterization

Under suitable regularity, full-support, and integrability conditions, the optimal value and $q$-function are jointly characterized by these three conditions (Jia and Zhou, 2023):

1. **Terminal condition.** $\widehat J(T,r,x)=-\eta x^2$.
2. **Normalization.** $\int_{\mathbb R}\exp(\widehat q(t,r,x,u)/\kappa)\,du=1$.
3. **Martingale condition.** For every initial state, along paths and actions generated by a full-support behavior policy, the following process must be a martingale:

$$
M_s=\widehat J(s,r_s^\pi,x_s^\pi)
    +\int_t^s[R(x_v^\pi,u_v^\pi)-\widehat q(v,r_v^\pi,x_v^\pi,u_v^\pi)]\,dv.
$$

These conditions imply $\widehat J=J^*$ and $\widehat q=q^*$.
The optimal policy is recovered as $\pi^*(u\mid t,r,x)=\exp(q^*(t,r,x,u)/\kappa)$.

### 3.3. Verification

Along a sample path, Itô's formula gives

$$
dJ^*(t,r_t,x_t)
  =[J_t^*+\mathcal L_r^{\mathbb P}J^*+u_tJ_x^*]\,dt+\sigma J_r^*\,dW_t^{\mathbb P}.
$$

By definition the drift in brackets equals $q^*(t,r_t,x_t,u_t)-R(x_t,u_t)$. Hence

$$
dM_t=dJ^*+(R-q^*)\,dt=\sigma J_r^*\,dW_t^{\mathbb P}.
$$

Under the integrability conditions, $M$ is a martingale. With frozen coefficients, the value is independent of $r$, so $J_r^*=0$ and $M$ is constant.

## 4. Actor–critic algorithm

We use the joint martingale characterization to learn the optimal value and policy jointly from episodes.

### 4.1. Critic

The critic follows the quadratic structure in Section 2.5:

$$
J_\phi(t,x)=a_\phi(t)x^2+b_\phi(t)x+c_\phi(t),\qquad
a_\phi(T)=-\eta,\quad b_\phi(T)=c_\phi(T)=0.
$$

### 4.2. Actor

$$
\pi_\psi(\cdot\mid t,x)=\mathcal N\left(m_\psi(t,x),\frac{\kappa}{2\lambda}\right),
\qquad m_\psi(t,x)=p_\psi(t)x+b_\psi(t).
$$

The coefficient functions are continuous and piecewise linear in normalized time remaining. The actor learns their values at the knots, as specified in Section 5.1. The associated $q$-function is

$$
q_\psi(t,x,u)=-\lambda(u-m_\psi(t,x))^2-\frac{\kappa}{2}\log\left(\frac{\pi\kappa}{\lambda}\right).
$$

This parameterization automatically satisfies $\int_{\mathbb R}\exp(q_\psi(t,x,u)/\kappa)\,du=1$.

### 4.3. Martingale residual

Discretize an episode from $t$ to $T$ into $N$ steps:

$$
\begin{aligned}
t_k&=t+k\Delta t,\qquad \Delta t=(T-t)/N,\qquad k=0,\dots,N,\\
u_k&\sim\pi_\psi(\cdot\mid t_k,x_k),\qquad x_{k+1}=x_k+u_k\Delta t,\\
R_k&=-\gamma\sigma^2(\beta_L+x_k\beta_H)^2-\lambda u_k^2.
\end{aligned}
$$

The episodic martingale residual is

$$
G_k=-\eta x_N^2-J_\phi(t_k,x_k)+\sum_{i=k}^{N-1}[R_i-q_\psi(t_i,x_i,u_i)]\,\Delta t.
$$

For the exact value and $q$-function, $\mathbb E[G_k\mid\mathcal F_{t_k}]=0$ in the continuous-time limit.

### 4.4. Parameter updates

Define the episodic loss $\mathcal L(\phi,\psi)=\tfrac12\sum_{k=0}^{N-1}G_k^2\Delta t$.
The gradient updates are

$$
\begin{aligned}
\phi&\leftarrow\phi+\alpha_\phi\sum_{k=0}^{N-1}G_k\nabla_\phi J_\phi(t_k,x_k)\Delta t,\\
\psi&\leftarrow\psi+\alpha_\psi\sum_{k=0}^{N-1}G_k
      \left[\sum_{i=k}^{N-1}\nabla_\psi q_\psi(t_i,x_i,u_i)\Delta t\right]\Delta t,\\
\nabla_\psi q_\psi&=2\lambda(u-m_\psi)\nabla_\psi m_\psi.
\end{aligned}
$$

Hold each collected trajectory fixed when differentiating the loss. The actor is updated to the Gibbs policy associated with the learned $q$-function.

### 4.5. Overall algorithm

1. Initialize $\phi$, $\psi$, the learning rates, and the time step.
2. Sample an action from the current actor and observe the next state and reward.
3. At the end of the episode, compute $G_k$ for each time step.
4. Update the critic and actor using the gradients above.
5. Generate another episode with the updated policy and repeat until the convergence criterion or training limit is reached.

## 5. Parameterization and numerical implementation

### 5.1. Parametric families

The LQ structure motivates a quadratic value and an affine policy mean in $x$. To improve numerical conditioning, define

$$
\begin{aligned}
x_*&=-\beta_L/\beta_H,\quad X=0.5,\quad
\tau=\frac{\sqrt{\lambda/\gamma}}{\sigma|\beta_H|},\\
y&=(x-x_*)/X,\quad s=(T-t)/\tau,\quad C=\lambda X^2/\tau.
\end{aligned}
$$

The critic, policy, and $q$-function are

$$
\begin{aligned}
J_\phi(t,x)&=-\eta x^2+(T-t)d_\kappa+C\min(1,s)[A(s)y^2+B(s)y+D(s)],\\
m_\psi(t,x)&=\frac{X}{\tau}[P(s)y+L(s)],\qquad
\pi_\psi=\mathcal N\left(m_\psi(t,x),\frac{\kappa}{2\lambda}\right),\\
q_\psi(t,x,u)&=-\lambda(u-m_\psi(t,x))^2-d_\kappa,\qquad
d_\kappa=\frac{\kappa}{2}\log\left(\frac{\pi\kappa}{\lambda}\right).
\end{aligned}
$$

The functions $A,B,D,P,L$ are continuous and piecewise linear in $s$. We keep the knots $0,0.25,0.5,0.75,1,1.5,2,3,4,6,9,13,20$ within the training interval and include its endpoint. Training estimates the values at these knots. The critic's factor $\min(1,s)$ enforces the terminal condition.

### 5.2. Numerical implementation

We freeze the parameter estimates available immediately before each execution date and calculate the martingale residual from Section 4.3. The knot parameters start at zero, and Adam minimizes the squared loss of the normalized residual $G/C$.

We set $\gamma=1$, $\lambda=2.1246821\times10^{-6}$, and $\kappa=2\times10^{-6}$. Training uses $\Delta t=1/1008$ years (four steps per trading session), 5,000 updates, 48 episodes per update, and three seeds. The initial actor and critic learning rates are 0.025 and 0.015, respectively. Gaussian innovations are paired with opposite signs during training.

### 5.3. Comparison with continuous-time HJB

We compare the minimum-cost HJB solution with the Gaussian policy learned by actor–critic. We measure policy accuracy by comparing the HJB optimal trading rate with the Gaussian policy mean. For stochastic RL execution we draw an action from the Gaussian policy:

$$
u^*_{\mathrm{HJB}}(t,x)=-\frac{2A(t)x+B(t)}{2\lambda},
\qquad u_{\mathrm{RL}}\sim\mathcal N\left(m_\psi(t,x),\frac{\kappa}{2\lambda}\right).
$$

**Validation results.** The table gives the residual RMSE averaged across three seeds on six initial inventories held out from training. The final interval uses $\eta=4.424\times10^{-5}$; the first two use $\eta=0$.

| Execution date | $\beta_L$ | $\beta_H$ | $\sigma$ | Trading sessions | Residual RMSE |
| --- | ---: | ---: | ---: | ---: | ---: |
| 2022-03-31 | −6.351 | −13.772 | 0.005334 | 63 | $3.26\times10^{-9}$ |
| 2024-05-31 | −5.081 | −7.928 | 0.001691 | 63 | $3.06\times10^{-9}$ |
| 2025-11-28 | −5.485 | −7.932 | 0.003826 | 22 | $3.79\times10^{-8}$ |

On 2022-03-31 with seed 1729, the relative policy RMSE against HJB was 5.97%, and the entropy-adjusted value RMSE was $8.03\times10^{-7}$. With 20,000 training updates, relative policy RMSE fell to 2.81–2.85% across three seeds.

**Application to market data.** We applied continuous-time HJB feedback and RL Gaussian execution over the final five trading sessions from 2025-12-23 to 2025-12-30. The results include 2 bp trading costs and final liquidation. The RL Gaussian result averages 250 execution paths, with an empirical 95% interval of 11.93–13.09 bp.

| Strategy | Cumulative net P&L (bp) |
| --- | ---: |
| Continuous-time HJB | 12.597 |
| RL Gaussian | 12.482 |

The actor–critic approximated the HJB optimal policy and value function.

## References

1. Jia, Y., and Zhou, X. Y. (2023). [q-Learning in Continuous Time](https://www.jmlr.org/papers/v24/22-0755.html). *Journal of Machine Learning Research*, 24(161), 1–61.
2. Hull, J., and White, A. (1990). Pricing interest-rate-derivative securities. *Review of Financial Studies*, 3(4), 573–592.
3. Author's midterm assignment (2026). *Continuous-Time IEF–TLT Hedging with the Hull–White Model: A Comparison of Smoothing Splines and Nelson–Siegel–Svensson*. Advanced Financial Mathematics.
