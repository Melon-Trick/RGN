"""Render measured joint costs and pair-support work from a private CBS survey."""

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
    rows = data["initial"]["unions"]
    strongest = rows[:8]
    labels = [f"{row['first']} + {row['second']}" for row in strongest]
    values = [row["gain_seconds"] for row in strongest]
    figure, axes = plt.subplots(1, 2, figsize=(12, 6))
    bars = axes[0].barh(labels, values, color="#247e9b")
    axes[0].invert_yaxis()
    axes[0].set_xlim(0, max(values) * 1.22)
    axes[0].set_xlabel("Marge exacte sur les deux minima de paire (s)")
    axes[0].set_title("Huit unions les plus fortes · groupes de quatre")
    for bar, value in zip(bars, values):
        axes[0].annotate(f"{value:.3f}",
                         (value, bar.get_y() + bar.get_height() / 2),
                         xytext=(5, 0), textcoords="offset points", va="center")
    work = data["support_work"]
    names = ["12 paires et\n66 solves conjoints", "Supports complets\npar horloge", "Supports avec\narrêt de suffixe"]
    costs = [data["initial"]["total_work"], work["initial"], work["reviewed"]]
    bars = axes[1].bar(names, costs, color=["#c77c26", "#247e9b", "#26845a"])
    axes[1].set_ylim(0, max(costs) * 1.2)
    axes[1].set_ylabel("Contrôles admis · reconstruction incluse")
    axes[1].set_title("Bancs séparés · pas un gain de quota natif")
    for bar, value in zip(bars, costs):
        axes[1].annotate(f"{value:,}".replace(",", " "),
                         (bar.get_x() + bar.get_width() / 2, value),
                         xytext=(0, 5), textcoords="offset points", ha="center")
    for axis in axes:
        axis.spines[["top", "right"]].set_visible(False)
    figure.suptitle("CBS exact · 24 retour · snapshot réel, admission individuelle relaxée", fontsize=14)
    figure.text(.5, .02,
                "Bleu : coûts joints certifiés · orange : solves complets · vert : détection optimisée\n"
                "Les supports détectent les 13 unions utiles ; ils ne calculent pas leur marge complète.",
                ha="center", fontsize=10)
    figure.tight_layout(rect=(0, .09, 1, .94))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    figure.savefig(args.output, dpi=150)
    plt.close(figure)


if __name__ == "__main__":
    main()
