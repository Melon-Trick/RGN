"""Plot measured numerical failures and original Studio work guards."""
import argparse
import json
import math
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.ticker import MaxNLocator


def render(source, output):
    figure, axes = plt.subplots(1, 2, figsize=(12, 5))
    cases = source["counterexamples"]
    values = [max(0., row["accepted_bound"] - row["input"]["optimum"])
              / math.ulp(row["input"]["optimum"]) for row in cases]
    labels = [f"Cas {i + 1} · {row['input']['terms']} termes" for i, row in enumerate(cases)]
    colors = ("#b54f49", "#25835b")
    for i, (values, name) in enumerate(((values, "Référence"), ([0.] * len(cases), "Correction"))):
        positions = [j + (i - .5) * .32 for j in range(len(cases))]
        axes[0].barh(positions, values, height=.28, color=colors[i], label=name)
        for position, value in zip(positions, values):
            axes[0].text(value + .04, position, f"{value:g}", va="center", fontsize=9)
    axes[0].set_yticks(range(len(cases)), labels)
    axes[0].set_xlim(0, 2.6)
    axes[0].set_xlabel("Dépassement de la feuille réalisable (ULP)")
    axes[0].xaxis.set_major_locator(MaxNLocator(integer=True))
    rows = source["studio"][:4]
    for i, (key, name) in enumerate((("baseline", "Référence"), ("candidate", "Correction"))):
        values = [row[key]["catalog"]["expansions"] for row in rows]
        positions = [j + (i - .5) * .32 for j in range(len(rows))]
        axes[1].barh(positions, values, height=.28, color=colors[i], label=name)
        if i:
            for position, value in zip(positions, values):
                axes[1].text(value + 12000, position, f"{value:,}".replace(",", " "),
                             va="center", fontsize=9)
    axes[1].set_yticks(range(4), ["12 aller", "12 retour", "24 aller", "24 retour"])
    axes[1].set_xlim(0, 1250000)
    axes[1].ticklabel_format(axis="x", style="sci", scilimits=(0, 0))
    axes[1].set_xlabel("Contrôles natifs · même quota")
    for axis in axes:
        axis.invert_yaxis()
        axis.grid(axis="x", alpha=.2)
        axis.set_axisbelow(True)
    figure.suptitle("CBS · objectif canonique corrigé · gardes conservés", fontsize=15)
    figure.text(.5, .88, "Clang 22 · Linux x86_64 · Release strict · sans fast-math", ha="center")
    handles, labels = axes[1].get_legend_handles_labels()
    figure.legend(handles, labels, loc="upper center", bbox_to_anchor=(.5, .845), ncol=2)
    figure.text(.5, .035,
                "Rouge : référence · vert : correction · 12 arrivent · 24 restent refusés au quota",
                ha="center", fontsize=10)
    figure.tight_layout(rect=(0, .08, 1, .84))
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
