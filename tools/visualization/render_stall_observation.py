"""Plot original progress failures and bounded later terminal observations."""
import argparse
import json
from pathlib import Path

import matplotlib.pyplot as plt
from matplotlib.lines import Line2D


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("summary", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    rows = [row for row in json.loads(args.summary.read_text(encoding="utf-8"))
            if "observed" in row]
    if not rows:
        parser.error("summary contains no observed failures")
    fig, axis = plt.subplots(figsize=(11, 5), constrained_layout=True)
    labels = []
    for index, row in enumerate(rows):
        observation = row["observed"]
        failures = observation["failures"]
        first = min(failure["seconds"] for failure in failures)
        end = observation["simulation_s"]
        axis.plot([first, end], [index, index], color="#768694", linewidth=2)
        axis.scatter(first, index, color="#c23b43", marker="^", s=65, zorder=3)
        axis.scatter(end, index, color="#187b62", s=45, zorder=3)
        axis.annotate(f"{observation['terminal_observed']} · {end:.2f} s",
                      (end, index), xytext=(8, 0), textcoords="offset points", va="center")
        labels.append(row["case"].removeprefix("16-").replace("quarter-turn", "rotation"))
    axis.axvline(30, color="#8e6424", linestyle="--", linewidth=1)
    axis.set(xlim=(0, max(36, max(r["observed"]["simulation_s"] for r in rows) + 6)),
             yticks=range(len(rows)), yticklabels=labels, xlabel="Temps simulé (s)")
    axis.invert_yaxis()
    axis.grid(axis="x", alpha=.2)
    axis.set_title("Sept alertes de stagnation, puis 16 terminaisons observées par scène\n"
                   "Réglages d'origine · verdicts d'échec conservés · observation bornée à 3 600 pas")
    axis.legend(handles=[
        Line2D([], [], marker="^", linestyle="", color="#c23b43", label="Première alerte native"),
        Line2D([], [], marker="o", linestyle="", color="#187b62", label="Tous les acteurs garés au repos"),
        Line2D([], [], linestyle="--", color="#8e6424", label="Ancienne limite de simulation : 1 800 pas")],
        loc="upper center", bbox_to_anchor=(.5, -.16), ncol=3, frameon=False, fontsize=9)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(args.output, dpi=160)
    plt.close(fig)


if __name__ == "__main__":
    main()
