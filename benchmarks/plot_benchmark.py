import csv
from pathlib import Path
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

folder = Path(__file__).resolve().parent / "results"
with (folder / "benchmark.csv").open() as source:
    rows = list(csv.DictReader(source))

fig, ax = plt.subplots(figsize=(8, 4.8))
for column, label in [("insert_ms", "Insertion"), ("find_ms", "Search"),
                      ("remove_ms", "Removal")]:
    ax.plot([int(row["n"]) for row in rows],
            [float(row[column]) for row in rows], marker="o", label=label)
ax.set_xscale("log")
ax.set_xlabel("Number of elements (log scale)")
ax.set_ylabel("Time for n operations, ms")
ax.set_title("AVL tree: sequential integer keys")
ax.grid(True, alpha=0.3)
ax.legend()
fig.tight_layout()
fig.savefig(folder / "benchmark.png", dpi=160)
