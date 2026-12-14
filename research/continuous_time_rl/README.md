# 기말과제 / Final Assignment — Continuous-Time RL for IEF–TLT Hedging

Final assignment (Parts 1–5) · [한국어](translations/final_assignment.ko.md) · [English](translations/final_assignment.en.md)

This directory implements Part 5 of the final assignment. The actor–critic uses the Part 4 episodic residual with fixed-sample gradients, as documented in [section5.tex](section5.tex). The [Hull–White calibration, Original HJB, and baseline replay](../treasury_etf_hedging/README.md) live in the midterm project. The RL scripts read its saved outputs and write their own experiment and replay results here.

## Reproduction

Run from this directory in Windows PowerShell. The learner uses C# compiled by PowerShell's built-in `Add-Type`, and the plot script uses the Windows .NET chart library. No downloads are needed. Use the same Windows PowerShell/.NET runtime for exact pseudo-random replay.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File run.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File summarize.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File backtest.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File verify.ps1
pdflatex -interaction=nonstopmode -halt-on-error report.tex
```

The scripts read the sibling Treasury ETF project outputs and write here by default. The data provenance includes SHA-256 hashes. `run.ps1` accepts `-Config` and `-Output`. The manuscript can be inserted directly via `section5.tex` using the report's relative asset paths.

The supplementary runs can be reproduced with the same entry point:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File run.ps1 -Config pilot.json -Output pilot
powershell -NoProfile -ExecutionPolicy Bypass -File run.ps1 -Config pilot_paired.json -Output pilot_paired
powershell -NoProfile -ExecutionPolicy Bypass -File run.ps1 -Config refinement.json -Output refinement
powershell -NoProfile -ExecutionPolicy Bypass -File run.ps1 -Config long_training.json -Output long_training
```

## Results

| File or directory | Contents |
| --- | --- |
| `results/parameters.csv` | Fixed coefficients, lagged source dates, original penalty schedule and grid |
| `results/metrics.csv`, `results/aggregate.csv` | Scores by seed and date/temperature averages, including final loss and held-out residual |
| Per-run `training.csv`, `weights.csv` | Batch diagnostics in original reward units and learned knot weights in scaled coordinates |
| Per-run `grid.csv`, `objective.csv` | Pointwise control/value comparisons and expected objective components for held-out starts |
| `results/figures/` | Policy densities, signed policy error, adjusted value error and loss |
| `pilot/`, `pilot_paired/`, `refinement/`, `long_training/` | Initial high-error run, paired follow-up, finer time grid, and longer three-seed follow-up |
| `backtest/ledger.csv`, `backtest/path_summary.csv` | Five historical sessions with deterministic mean execution, Gaussian rate shock paths, and saved HJB accounting |

The six evaluation inventories include extrapolation beyond the training interval. The objective CSV contains exact first/second-moment expectations for the discretized policies, plus independently sampled martingale diagnostics. Gaussian evaluation paths draw new innovations at each Euler step. The historical replay draws one shock per trading session and holds it over the session, matching the timing of the original close-to-close accounting.

The benchmark integrates the legacy Riccati equations by RK4 after fitting, with an internal step-halving check. The actor and critic consume no Riccati coefficients. An entropy correction aligns the learned and original value levels. On the first date, the long-budget follow-up achieved 2.81–2.85% relative rate RMSE over three seeds at the middle temperature. The 27-run main grid preserves the common-budget comparison across dates and temperatures.
