"""Render native Engine route/cost captures from the coordination contract test."""
from __future__ import annotations

import argparse
import csv
from pathlib import Path

import matplotlib.pyplot as plt


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    with args.source.open(encoding="utf-8", newline="") as stream:
        rows = list(csv.DictReader(stream))
    modes = (
        ("baseline", "Sans pression", "#617186", "-"),
        ("busy", "Pression 2", "#d47a18", "-"),
        ("expired", "Pression expirée", "#008799", "--"),
    )
    figure = plt.figure(figsize=(11, 6), layout="constrained")
    view = figure.add_subplot(121, projection="3d")
    costs = figure.add_subplot(122)
    for index, (mode, label, color, style) in enumerate(modes):
        points = [row for row in rows if row["mode"] == mode]
        if not points:
            raise ValueError(f"missing native route: {mode}")
        coordinates = [[float(row[axis]) for row in points] for axis in ("x", "y", "z")]
        view.plot(*coordinates, label=label, color=color, linestyle=style, linewidth=3)
        cost = float(points[0]["cost"])
        costs.bar(index, cost, color=color, width=.6)
        costs.text(index, cost, f"{cost:.2f}", ha="center", va="bottom")
    values = [float(row[axis]) for row in rows for axis in ("x", "y", "z")]
    low, high = min(values), max(values)
    margin = max((high - low) * .12, .01)
    for axis in ("x", "y", "z"):
        getattr(view, f"set_{axis}lim")(low - margin, high + margin)
        getattr(view, f"set_{axis}label")(f"{axis.upper()} (m)")
    view.set_box_aspect((1, 1, 1))
    view.set_title("Trajets natifs · Volume")
    view.legend(loc="upper left", fontsize=9)
    costs.set_xticks(range(len(modes)), [entry[1] for entry in modes], rotation=15)
    costs.set_ylabel("Coût de recherche")
    costs.set_title("Même départ, même arrivée")
    costs.margins(y=.15)
    costs.spines[["top", "right"]].set_visible(False)
    figure.suptitle("Engine · congestion et expiration", fontsize=17, weight="bold")
    args.output.parent.mkdir(parents=True, exist_ok=True)
    figure.savefig(args.output, dpi=150)
    plt.close(figure)


if __name__ == "__main__":
    main()
