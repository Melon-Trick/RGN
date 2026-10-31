"""Render retained private Ground journey outcomes and an actual observation trace."""

import argparse
import csv
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


def render(summary, trace, destination, arrival_tolerance):
    data = json.loads(summary.read_text(encoding="utf8"))
    with trace.open(encoding="utf8") as source:
        rows = list(csv.DictReader(source))
    fig, (outcomes, distance) = plt.subplots(1, 2, figsize=(12, 4.5))
    colors = {"driver": "#d17a22", "support": "#9255a6", "limit": "#64748b"}
    labels = {"driver": "Ajustement refusé", "support": "Support refusé", "limit": "Plafond de pas"}
    categories = list(dict.fromkeys(row["category"] for row in data["categories"]))
    for index, platform in enumerate(("windows", "linux")):
        selected = [row for row in data["categories"] if row["platform"] == platform]
        positions = [value + (index - .5) * .36 for value in range(len(categories))]
        bottom = [0] * len(categories)
        for key, color in colors.items():
            values = [row[key] for row in selected]
            outcomes.bar(positions, values, .32, bottom=bottom, color=color,
                         label=labels[key] if index == 0 else None,
                         hatch="//" if index else None, edgecolor="white")
            bottom = [a + b for a, b in zip(bottom, values)]
    outcomes.set_xticks(range(len(categories)), ["Plat\nlinéaire", "Obstacle\nlinéaire",
                                                "Obstacle\nmode 7", "Obstacle\nmode 8"])
    outcomes.set_ylim(0, 13)
    outcomes.set_ylabel("Parcours (12 variantes par famille et OS)")
    outcomes.set_title("0/48 allers-retours par OS")
    outcomes.legend(fontsize=8, loc="lower left")
    tail = rows[-300:]
    distance.plot([int(row["tick"]) for row in tail], [float(row["distance"]) for row in tail],
                  color="#007c91", label="Distance réellement observée")
    distance.axhline(arrival_tolerance, color="#c03636", linestyle="--", label="Rayon de la fixture")
    distance.set(title="Plat linéaire · Windows · cas 4", xlabel="Pas physique", ylabel="Distance au but (m)")
    distance.legend(fontsize=8)
    distance.grid(alpha=.25)
    fig.suptitle("Composition privée World → Ground · Release · diagnostic, pas une qualification")
    fig.text(.5, .01, "Barres : Windows à gauche ; Linux hachuré à droite. Traces et refus conservés.",
             ha="center", fontsize=9)
    fig.tight_layout(rect=(0, .04, 1, .94))
    fig.savefig(destination, dpi=150)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("summary", type=Path)
    parser.add_argument("trace", type=Path)
    parser.add_argument("destination", type=Path)
    parser.add_argument("--arrival-tolerance", type=float, required=True)
    arguments = parser.parse_args()
    render(arguments.summary, arguments.trace, arguments.destination, arguments.arrival_tolerance)
