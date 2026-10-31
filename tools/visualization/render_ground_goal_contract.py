"""Render requested/resolved goal radii from a retained native physical witness."""

import argparse
from pathlib import Path
import re

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Circle


def vector(text, key):
    return [float(value) for value in re.search(key + r"=([^\s]+)", text).group(1).split(",")]


def render(source, destination, tolerance):
    text = source.read_text(encoding="utf8")
    requested, resolved, actual = (vector(text, key) for key in ("requested", "leaf_endpoint", "position"))
    if any(point[1] != actual[1] for point in (requested, resolved)):
        raise ValueError("This x/z section requires equal native y coordinates")
    fig, axis = plt.subplots(figsize=(7, 5))
    for point, color, label, style in ((requested, "#64748b", "But demandé", "--"),
                                       (resolved, "#007c91", "But résolu", "-")):
        center = point[0] - actual[0], point[2] - actual[2]
        axis.add_patch(Circle(center, tolerance, fill=False, color=color, linestyle=style))
        axis.scatter(*center, color=color, label=label)
    axis.scatter(0, 0, color="#111827", marker="x", s=70, label="Corps réellement immobile")
    axis.set(xlabel="x relatif au corps (m)", ylabel="z relatif au corps (m)",
             title="Même rayon · buts distincts · témoin physique natif")
    axis.set_aspect("equal")
    axis.autoscale_view()
    axis.grid(alpha=.2)
    axis.legend(fontsize=9)
    fig.tight_layout()
    fig.savefig(destination, dpi=150)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path)
    parser.add_argument("--tolerance", type=float, required=True)
    arguments = parser.parse_args()
    render(arguments.source, arguments.destination, arguments.tolerance)
