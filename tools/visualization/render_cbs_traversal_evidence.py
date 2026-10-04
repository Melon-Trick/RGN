"""Compare measured work and scratch from paired native Studio summaries."""
import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


def render(rows, output):
    """Rows carry baseline/candidate catalog metrics; axes share each unit's scale."""
    labels = [row["name"].removeprefix("catalog-").replace("-volume-", " ")
              .replace("False", "aller").replace("True", "retour") for row in rows]
    figure, axes = plt.subplots(1, 2, figsize=(12, 5.2))
    positions = list(range(len(rows)))
    for axis, key, unit in zip(axes, ("expansions", "search_bytes"),
                               ("Travail payé (unités)", "Pic scratch (octets)")):
        before = [row["baseline"]["catalog"][key] for row in rows]
        after = [row["candidate"]["catalog"][key] for row in rows]
        axis.barh([p - .17 for p in positions], before, height=.3,
                  color="#7d8b9a", label="Référence")
        bars = axis.barh([p + .17 for p in positions], after, height=.3,
                         color="#26845a", label="Parcours partagé")
        for bar, value in zip(bars, after):
            axis.annotate(f"{value:,}".replace(",", " "),
                          (bar.get_width(), bar.get_y() + bar.get_height() / 2),
                          xytext=(5, 0), textcoords="offset points", va="center", fontsize=9)
        axis.set_yticks(positions, labels)
        axis.invert_yaxis()
        axis.set_xlim(0, max(before + after) * 1.27)
        axis.set_xlabel(unit)
        axis.ticklabel_format(axis="x", style="sci", scilimits=(0, 0))
        axis.grid(axis="x", alpha=.2)
        axis.set_axisbelow(True)
    figure.suptitle("CBS · parcours partagé · ressources conservées", fontsize=16)
    figure.text(.5, .90, "Linux x86_64 · Clang 22 Release · CPU · quatre catalogues originaux",
                ha="center", fontsize=10)
    figure.text(.5, .035, "Gris : référence · vert : extraction · égalité exacte sur les quatre cas",
                ha="center", fontsize=10)
    figure.tight_layout(rect=(0, .07, 1, .88))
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
