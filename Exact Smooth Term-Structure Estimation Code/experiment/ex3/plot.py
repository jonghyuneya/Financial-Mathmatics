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


def rates(ax, title):
    ax.set(title=title, xlabel="Time to maturity (years)", ylabel="Rate (%)",
           xlim=(0, 30), ylim=(0, 4), yticks=np.arange(0, 4.1, 0.5))
    ax.legend(loc="lower right")


def euribor(ax):
    for k, color, style in [(1, blue, "-"), (3, teal, "--"), (6, orange, "-.")]:
        ax.plot(t, 100*data[f"F{k}"], style, color=color, label=f"{k}M Euribor")
    rates(ax, "(b) Euribor simple forward rates")


fig, ax = plt.subplots(figsize=(9, 4.6), layout="constrained")
ax.plot(t, data["ois_g"], color=teal)
ax.set(title="EONIA OIS discount factor", ylabel="g(t)", xlabel="Time to maturity (years)", xlim=(0, 30))
save(fig, "discount.png")

for include_yield, filename in [(True, "comparison.png"), (False, "forward.png")]:
    fig, (ois, term) = plt.subplots(2, 1, figsize=(9, 8), layout="constrained")
    if include_yield:
        ois.plot(t, 100*data["ois_yield"], color=blue, label="Zero-coupon yield")
    ois.plot(t, 100*data["ois_forward"], "--" if include_yield else "-",
             color=orange, label="Instantaneous forward rate")
    rates(ois, "(a) EONIA OIS rates" if include_yield else "(a) EONIA OIS instantaneous forward rate")
    euribor(term)
    save(fig, filename)
