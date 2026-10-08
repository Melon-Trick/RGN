"""Render measured paid work from the native pair-support catalog receipt."""
import argparse
import json
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt


def render(receipt, output):
    data = json.loads(receipt.read_text(encoding="utf-8"))
    if not data["passed"]:
        raise ValueError("Catalog receipt did not pass")
    rows = sorted((row for row in data["rows"] if row["compiler"] == "gcc"),
                  key=lambda row: row["variant"])
    if len(rows) != 4:
        raise ValueError("Expected four catalog transformations")
    metrics = [{key: int(value) for key, value in
                (item.split("=", 1) for item in row["metrics"].split()[1:])}
               for row in rows]
    fig, ax = plt.subplots(figsize=(9, 4.8), layout="constrained")
    labels = ["Original", "Ordre inversé", "Échelle ×2", "Axes permutés"]
    bottom = [0] * 4
    for label, values, color in [
        ("Préparation", [row["prepared"] for row in metrics], "#507eaf"),
        ("Supports natifs", [row["support"] for row in metrics], "#37a086"),
        ("Relations", [row["work"] - row["prepared"] - row["support"] for row in metrics], "#df9d49"),
    ]:
        ax.bar(labels, values, bottom=bottom, label=label, color=color)
        bottom = [a + b for a, b in zip(bottom, values)]
    for index, value in enumerate(bottom):
        ax.text(index, value + 17000, f"{value:,}".replace(",", " "), ha="center")
    ax.axhline(1000000, color="#a94747", linestyle="--", label="Quota du banc")
    ax.set_ylim(0, 1100000)
    ax.set_ylabel("Contrôles payés")
    ax.set_title("Supports de paires : mêmes 53 unions possibles / 13 incompatibles")
    ax.legend(loc="upper center", ncol=2, frameon=False)
    ax.grid(axis="y", alpha=.18)
    ax.set_axisbelow(True)
    fig.text(.5, -.02, "24 acteurs · géométrie native · holding relaxé · recherche active non mesurée",
             ha="center", fontsize=9)
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=160, bbox_inches="tight")
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("receipt", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    render(args.receipt, args.output)
