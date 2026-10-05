"""Render measured finite-contract coverage; never imply physical arrivals."""
import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.ticker import MaxNLocator


def render(platforms, output):
    figure, axes = plt.subplots(1, 2, figsize=(12, 5))
    groups = (("cases", "probes", "corners"), ("feasible", "paid_prefixes", "empty"))
    labels = {"cases": "Cas finis", "probes": "Paires couvertes", "corners": "Corners évalués",
              "feasible": "Départs faisables", "paid_prefixes": "Préfixes refusés",
              "empty": "Domaines certifiés vides"}
    colors = ("#7d8b9a", "#26845a")
    for axis, keys in zip(axes, groups):
        maximum = max(p["metrics"][key] for p in platforms for key in keys)
        for i, platform in enumerate(platforms):
            positions = [j + (i - .5) * .32 for j in range(len(keys))]
            values = [platform["metrics"][key] for key in keys]
            bars = axis.barh(positions, values, height=.28, color=colors[i], label=platform["name"])
            if i == 1:
                for bar, value in zip(bars, values):
                    axis.annotate(f"{value:,}".replace(",", " "),
                                  (value, bar.get_y() + bar.get_height() / 2),
                                  xytext=(4, 0), textcoords="offset points", va="center", fontsize=9)
        axis.set_yticks(range(len(keys)), [labels[key] for key in keys])
        axis.invert_yaxis()
        axis.set_xlim(0, maximum * 1.3)
        axis.xaxis.set_major_locator(MaxNLocator(4))
        axis.ticklabel_format(axis="x", style="sci", scilimits=(0, 0))
        axis.set_xlabel("Observations mesurées")
        axis.grid(axis="x", alpha=.2)
        axis.set_axisbelow(True)
    figure.suptitle("CBS · enveloppes toutes routes · contrat fini", fontsize=15)
    figure.text(.5, .88, "Linux / Windows x86_64 · O2 strict · sans fast-math", ha="center")
    figure.text(.5, .035, "Gris : Clang 22 · vert : GCC 13 · comptes identiques · préfixes sur cas échantillonnés",
                ha="center", fontsize=10)
    figure.tight_layout(rect=(0, .08, 1, .84))
    figure.savefig(output, dpi=160)
    plt.close(figure)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    render(json.loads(args.source.read_text(encoding="utf-8"))["platforms"], args.output)


if __name__ == "__main__":
    main()
