from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np

results = Path(__file__).resolve().parent / "results"
data = np.genfromtxt(results / "curves.csv", names=True, delimiter=",")
t = data["years"]
blue, orange, teal, purple = "#214e89", "#bf5020", "#008073", "#78469c"
plt.rcParams.update({"axes.spines.top": False, "axes.spines.right": False,
                     "axes.grid": True, "grid.color": "#e4e9ee",
                     "legend.frameon": False, "lines.linewidth": 1.8})


def save(fig, name):
    fig.savefig(results / name, dpi=180)
    plt.close(fig)


cases = [
    ("original", "(a) Original prices", blue, "-"),
    ("optimal", "(b) Optimal prices", orange, "-"),
    ("original_fixed", "(c) Original prices, fixed r = 5.50%", teal, "--"),
    ("optimal_fixed", "(d) Optimal prices, fixed r = 5.50%", purple, "--"),
]

# Figure 1. Keep the paper's axis ticks without extrapolating beyond the last gilt.
fig, panels = plt.subplots(2, 2, figsize=(12, 8), layout="constrained")
for ax, (key, title, _, _) in zip(panels.flat, cases):
    ax.plot(t, 100 * data[key+"_yield"], color=blue, label="Zero-coupon yield")
    ax.plot(t, 100 * data[key+"_forward"], "--", color=orange, label="Instantaneous forward rate")
    ax.set(title=title, xlabel="Time to maturity (years)", ylabel="Rate (%)",
           xlim=(0, 14), xticks=range(0, 15, 2), ylim=(0, 12), yticks=range(0, 13, 2))
    ax.legend(loc="lower right")
save(fig, "comparison.png")

for field, title, unit, filename in [
    ("g", "Discount factor", "g(t)", "discount.png"),
    ("forward", "Instantaneous forward rate", "f(t) (%)", "forward.png"),
]:
    fig, (ax, diff) = plt.subplots(2, 1, figsize=(10, 7), sharex=True,
                                  height_ratios=[2, 1], layout="constrained")
    fig.suptitle("UK gilts   /   " + title + "   /   04 Sep 1996", weight="bold")
    baseline = data["original_"+field]
    for key, label, color, style in cases:
        values = data[key+"_"+field]
        marks = dict(marker="o", markevery=(36, 180), markersize=5, markerfacecolor="white", markeredgewidth=1.5, zorder=6) if key == "original_fixed" else {}
        ax.plot(t, values * (1 if field == "g" else 100), style, color=color, label=label, **marks)
        diff.plot(t, 10000 * (values-baseline), style, color=color, lw=1.5, **marks)
    ax.set(ylabel=unit, xlim=(0, t[-1]))
    ax.legend(loc="lower left" if field == "g" else "upper left", fontsize=9)
    diff.set(xlabel="Time to maturity (years)", title="Difference from (a)",
             ylabel="Δg(t) × 10,000" if field == "g" else "Δf(t) (bp)")
    save(fig, filename)

# Separate panel for the nearly overlapping original-price fits.
fig, (discount, rates) = plt.subplots(2, 1, figsize=(8, 6), sharex=True, layout="constrained")
fig.suptitle(cases[2][1], weight="bold")
discount.plot(t, data["original_fixed_g"], color=teal)
discount.set(ylabel="Discount factor g(t)", xlim=(0, t[-1]))
rates.plot(t, 100*data["original_fixed_yield"], color=blue, label="Zero-coupon yield")
rates.plot(t, 100*data["original_fixed_forward"], "--", color=orange, label="Instantaneous forward rate")
rates.set(xlabel="Time to maturity (years)", ylabel="Rate (%)", ylim=(0, 12))
rates.legend(loc="lower right")
save(fig, "case_c.png")
