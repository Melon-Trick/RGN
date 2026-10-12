"""Render retained CBS diagnostic clocks; no performance verdict is inferred."""
import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


def render(report, output):
    native = [r for r in report["native"] if r["role"] == "phase"]
    finite = [r for r in report["finite"] if r["limit"] == 100000000]
    cases = sorted({r["case"] for r in finite})
    fig, axes = plt.subplots(2, 1, figsize=(11, 8), constrained_layout=True)
    x = np.arange(len(native))
    search = [next(p["ms"]["median"] for p in r["phases"] if p["phase"] == "search") / 1000 for r in native]
    capture = [next(p["ms"]["median"] for p in r["phases"] if p["phase"] == "capture") / 1000 for r in native]
    outside = [(r["recovery_ms"]["median"] - sum(p["ms"]["median"] for p in r["phases"])) / 1000 for r in native]
    initial = [(r["build_ms"]["median"] - r["recovery_ms"]["median"]) / 1000 for r in native]
    axes[0].bar(x, initial, label="Monde et requêtes initiales", color="#475569")
    axes[0].bar(x, outside, bottom=initial, label="Catalogue hors scheduler", color="#9ca3af")
    axes[0].bar(x, capture, bottom=np.array(initial) + outside, label="Capture scheduler", color="#fbbf24")
    axes[0].bar(x, search, bottom=np.array(initial) + outside + capture, label="Recherche + contrôles physiques", color="#2563eb")
    axes[0].set_xticks(x, ["Aller exact", "Aller mixte exact", "Retour ordre 1,25", "Retour repère exact", "Mixte · diagnostic 10M"])
    axes[0].set_ylabel("Secondes · passage initial")
    axes[0].set_title("Natif livré · planification initiale · 4 scènes aux quotas d’origine + 1 essai à 10M")
    axes[0].legend(fontsize=8, loc="lower left")
    for i, row in enumerate(native):
        scheduler = sum(p["ms"]["median"] for p in row["phases"])
        axes[0].text(i, row["build_ms"]["median"] / 1000 + .8,
                     f"CBS {scheduler:.0f} ms", ha="center", fontsize=9)
    axes[0].set_ylim(0, max(r["build_ms"]["median"] for r in native) / 1000 + 6)
    x = np.arange(len(cases))
    for kind, shift, label, color in (("FEASIBLE", -.2, "Première solution du modèle", "#16a34a"),
                                      ("SOLVE", .2, "Résolution avec preuve d’optimum", "#9333ea")):
        selected = [next(r for r in finite if r["case"] == case and r["kind"] == kind) for case in cases]
        axes[1].bar(x + shift, [r["query_ms"]["median"] for r in selected], width=.4, label=label, color=color)
    axes[1].set_xticks(x, ["A", "A mixte", "A ordre", "A repère", "R", "R mixte", "R ordre", "R repère"])
    axes[1].set_ylabel("Millisecondes · médiane")
    axes[1].set_title("Noyau privé · certificats figés · plafond diagnostic 100M")
    axes[1].legend(fontsize=8)
    for ax in axes:
        ax.grid(axis="y", alpha=.2)
        ax.set_axisbelow(True)
    fig.suptitle("CBS : le compteur de travail ne représente pas une durée", fontsize=14)
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=150)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("report", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    render(json.loads(args.report.read_text(encoding="utf-8")), args.output)
