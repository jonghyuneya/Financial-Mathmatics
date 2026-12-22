import csv
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

with open("results/hedge.csv", newline="") as stream:
    rows = list(csv.DictReader(stream))
labels = [r["years"] + "Y" for r in rows]
ratios = [100 * float(r["notional_ratio"]) for r in rows]
colors = ["#cc5532" if v < 0 else "#126c69" if v > 1 else "#547494" for v in ratios]
fig, ax = plt.subplots(figsize=(10, 5.4))
fig.subplots_adjust(left=.09, right=.98, top=.80, bottom=.18)
fig.text(.09, .91, "Hedging a 13-year USD payer swap", fontsize=19, weight="bold")
fig.text(.09, .85, "Receiver swap notional as a percentage of payer notional    /    01 Oct 2012", color="#405364")
bars = ax.bar(labels, ratios, color=colors, width=.65)
ax.bar_label(bars, labels=[f"{v:+.3f}%" for v in ratios], padding=5, fontsize=9)
ax.set_ylim(-9, 75)
ax.set_yticks(range(0, 71, 10), [f"{n}%" for n in range(0, 71, 10)])
ax.set_axisbelow(True)
ax.grid(axis="y", color="#e4e9ed")
ax.axhline(0, color="#536475", lw=.9)
ax.spines[:].set_visible(False)
ax.tick_params(length=0)
ax.set_xlabel("Swap maturity", labelpad=12)
fig.text(.09, .035, "Positive = receive fixed     /     Negative = pay fixed", color="#405364")
fig.savefig("results/hedge.png", dpi=160)
