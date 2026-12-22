"""Plot the C++ outputs from the ex2 directory."""
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np

data = np.genfromtxt("results/curves.csv", delimiter=",", names=True)
t = data["years"]
fig, axes = plt.subplots(3, 2, figsize=(12, 10), sharey="row", layout="constrained")
fig.suptitle("USD single curve    /    01 Oct 2012", fontsize=18, weight="bold")
for col, (prefix, title) in enumerate([("bootstrap", "Traditional bootstrap"),
                                        ("smooth", "Pseudoinverse")]):
    axes[0, col].set_title(title, pad=12, fontsize=14)
    for row, ax in enumerate(axes[:, col]):
        if row == 0:
            ax.plot(t, data[prefix+"_g"], color="#126d65", lw=2, label="Discount factor")
        else:
            ax.plot(t, 100*data[prefix+"_forward"], color="#ce552c", lw=1.4, label="Instantaneous forward")
            ax.plot(t, 100*data[prefix+"_yield"], color="#214c88", lw=2, label="Zero yield")
        ax.set(xlim=(0, 1 if row == 2 else t[-1]), xlabel="Maturity (years)")
        if col == 0:
            ax.set_ylabel(["g(t)", "Rate (%)", "First year (%)"][row])
        if row == 2:
            ax.set_ylim(0, 0.85)
        ax.grid(color="#e3e8ee")
        ax.spines[["top", "right"]].set_visible(False)
        ax.legend(frameon=False, loc="lower left" if row == 0 else "upper left")
fig.savefig("results/comparison.png", dpi=170)
