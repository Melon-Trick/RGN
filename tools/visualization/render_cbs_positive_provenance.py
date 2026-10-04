"""Render measured CBS positive certificates and their observed use."""
import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    rows = json.loads(args.source.read_text(encoding="utf-8"))
    labels = [row["name"].removeprefix("catalog-").replace("-volume-False", " aller")
              .replace("-volume-True", " retour").replace("-mixed", " corps")
              .replace("-order", " ordre").replace("-transform", " repère") for row in rows]
    profiles = [row["profile"] for row in rows]
    figure, axes = plt.subplots(1, 2, figsize=(13.5, 6), sharey=True)
    left = [0] * len(rows)
    for field, label, color in [("unique_enriched_bits_read", "Lus au moins une fois", "#27845b"),
                                ("evicted_unused_bits", "Évincés sans lecture", "#ba7735"),
                                ("resident_unused_bits", "Restants sans lecture", "#8194a1")]:
        values = [profile[field] for profile in profiles]
        axes[0].barh(labels, values, left=left, label=label, color=color)
        left = [a + b for a, b in zip(left, values)]
    for i, value in enumerate(left):
        axes[0].annotate(f"{value:,}".replace(",", " "), (value, i),
                         xytext=(4, 0), textcoords="offset points", va="center", fontsize=9)
    shares = [100 * profile["enrichment_charges"] / profile["charges"] for profile in profiles]
    bars = axes[1].barh(labels, shares, color="#347eb7")
    for bar, profile, share in zip(bars, profiles, shares):
        text = f"{share:.2f} % · {profile['enrichment_charges']:,}".replace(",", " ")
        axes[1].annotate(text, (bar.get_width(), bar.get_y() + bar.get_height()/2),
                         xytext=(4, 0), textcoords="offset points", va="center", fontsize=9)
    axes[0].invert_yaxis()
    axes[0].set_xlim(0, max(left)*1.17)
    axes[0].set_xlabel("Nouveaux certificats positifs mesurés (bits)")
    axes[0].legend(loc="lower right", fontsize=9)
    axes[1].set_xlim(0, max(shares)*1.6)
    axes[1].set_xlabel("Part des contrôles payés dans l’enrichissement (%)")
    for axis in axes:
        axis.grid(axis="x", alpha=.2)
        axis.set_axisbelow(True)
    figure.suptitle("CBS · provenance et usage du cache positif", fontsize=16)
    figure.text(.5, .91, "Linux x86_64 · Clang 22 Release · CPU · dix scènes, métriques exactes",
                ha="center", fontsize=11)
    figure.text(.5, .025, "Mesure au même parcours · une lecture ne mesure pas le travail économisé · huit 24 au quota",
                ha="center", fontsize=10)
    figure.tight_layout(rect=(0, .06, 1, .88))
    figure.savefig(args.output, dpi=160)
    plt.close(figure)


if __name__ == "__main__":
    main()
