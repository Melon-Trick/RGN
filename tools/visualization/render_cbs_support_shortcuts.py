"""Show already-read exclusion certificates hidden by aggregate cache returns."""
import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("summary", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    data = json.loads(args.summary.read_text(encoding="utf-8"))
    rows = data["cases"]
    labels = []
    for row in rows:
        name = row["name"].removeprefix("catalog-").replace("-volume-", " ")
        labels.append(name.replace("False", "aller").replace("True", "retour")
                      .replace("mixed", "corps").replace("order", "ordre")
                      .replace("transform", "repère"))
    figure, axes = plt.subplots(1, 2, figsize=(13, 5.6))
    for axis, key, title, color in zip(
        axes, ("complete_scalar_no_path", "prunable_calls"),
        ("Certificats complets non transmis", "Appels avec une suppression prouvée"),
        ("#247e9b", "#26845a"),
    ):
        values = [row["profile"][key] for row in rows]
        bars = axis.barh(labels, values, color=color)
        for bar, value in zip(bars, values):
            axis.annotate(str(value), (bar.get_width(), bar.get_y() + bar.get_height()/2),
                          xytext=(5, 0), textcoords="offset points", va="center", fontsize=10)
        axis.invert_yaxis()
        axis.set_title(title, fontsize=12)
        axis.set_xlabel("Nombre d’appels · départs nuls · minima agrégés finis")
        axis.set_xlim(0, max(1, max(values)) * 1.18)
        axis.grid(axis="x", alpha=.2)
        axis.set_axisbelow(True)
    figure.suptitle("CBS · preuves présentes dans la lecture du cache", fontsize=16)
    figure.text(.5, .89, "Linux x86_64 · Clang 22 Release · CPU · diagnostic isolé",
                ha="center", fontsize=11)
    figure.text(.5, .025, "Bleu : noPath complet lu · vert : retrait justifié avec un autre domaine singleton",
                ha="center", fontsize=10)
    figure.tight_layout(rect=(0, .06, 1, .88))
    figure.savefig(args.output, dpi=160)
    plt.close(figure)


if __name__ == "__main__":
    main()
