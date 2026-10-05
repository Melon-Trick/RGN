"""Render retained work and PMR refusals from isolated CBS experiments."""
import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


def render(source, output):
    figure, axes = plt.subplots(1, 2, figsize=(12, 7))
    colors = {True: "#25835b", False: "#b54f49"}
    cases = [(variant["label"], row) for variant in source["variants"]
             for row in variant["studio"]]
    labels = [f"{name} · {row['name'].replace('catalog-', '').replace('-volume-False', ' aller').replace('-volume-True', ' retour')}"
              for name, row in cases]
    for axis, metric, unit in zip(axes, ("expansions", "search_bytes"), ("Contrôles", "Octets PMR")):
        values = [row["candidate"]["catalog"][metric] - row["baseline"]["catalog"][metric]
                  for _, row in cases]
        axis.barh(range(len(cases)), values, color=[colors[v <= 0] for v in values])
        axis.set_yticks(range(len(cases)), labels)
        axis.invert_yaxis()
        axis.axvline(0, color="#444444", linewidth=.8)
        axis.grid(axis="x", alpha=.2)
        axis.set_axisbelow(True)
        axis.set_xlabel(f"Variation mesurée · {unit}")
        span = max(values) - min(values)
        axis.set_xlim(min(values) - .08 * span, max(max(values) * 1.25, .12 * span))
        for index, value in enumerate(values):
            if value > 0:
                axis.text(value + .012 * span, index, f"+{value:,}".replace(",", " "),
                          va="center", fontsize=8, color=colors[False])
            elif value == 0:
                axis.plot(0, index, marker="|", color=colors[True], markersize=6)
    axes[1].tick_params(labelleft=False)
    figure.suptitle("CBS · groupes entiers · essais refusés", fontsize=15)
    figure.text(.5, .915, "Clang 22 · Linux x86_64 · Release CPU · mêmes scènes et quotas", ha="center")
    figure.text(.5, .035, "Vert : baisse ou égalité · rouge : hausse refusée · arrêt au premier garde échoué",
                ha="center", fontsize=10)
    figure.tight_layout(rect=(0, .065, 1, .90))
    figure.savefig(output, dpi=160)
    plt.close(figure)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    render(json.loads(args.source.read_text(encoding="utf-8")), args.output)


if __name__ == "__main__":
    main()
