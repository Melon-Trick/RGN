#!/usr/bin/env python3
"""Render native formation target evidence, without inventing connecting paths."""
from __future__ import annotations

import argparse
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Circle
import numpy as np


def render(source: Path, output: Path) -> None:
    data = np.atleast_1d(np.genfromtxt(source, delimiter=",", names=True))
    if set(data["phase"]) != {0, 1, 2}:
        raise ValueError("Expected three native placement phases")
    if not np.all(np.isfinite(data.tolist())):
        raise ValueError("Non-finite native evidence")
    if np.any(data["z"] != 0):
        raise ValueError("This view requires planar native targets")
    fig, axes = plt.subplots(1, 3, figsize=(14, 7), layout="constrained", facecolor="#f4f7fa")
    colors = plt.get_cmap("tab10")
    for phase, ax, title in zip(range(3), axes, ("Chevron", "Passage étroit", "Regroupement"), strict=True):
        rows = data[data["phase"] == phase]
        if len(set(rows["agent"])) != len(rows) or len(set(rows["slot"])) != len(rows):
            raise ValueError("Native assignments are not unique")
        width = rows["passage_width"][0]
        if width:
            for edge in (-width / 2, width / 2):
                ax.axvline(edge, color="#62758a", ls="--", lw=1.5)
        for row in rows:
            ax.add_patch(Circle((row["y"], row["x"]), row["radius"],
                                facecolor=colors(int(row["agent"]) - 1), edgecolor="#26394b"))
            ax.annotate(str(int(row["agent"])), (row["y"], row["x"]),
                        ha="center", va="center", color="white", fontsize=9)
        ax.set(xlabel="Y (m)", ylabel="X (m)",
               title=f"{title}\n{rows['milliseconds'][0]:.3f} ms · {int(rows['evaluations'][0])} évaluations",
               xlim=(float(data["y"].min()) - 1, float(data["y"].max()) + 1),
               ylim=(float(data["x"].min()) - 1, float(data["x"].max()) + 1))
        ax.set_aspect("equal")
        ax.grid(alpha=.15)
    fig.suptitle("Cibles de formation · calcul natif", fontsize=19)
    fig.supxlabel("Cercles : corps aux cibles · couleurs et numéros : agents · pointillés : largeur fournie", fontsize=11)
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=150)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    render(args.source, args.output)
