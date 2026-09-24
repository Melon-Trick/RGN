"""Render native reachable-slot assignment and physical flight trajectories."""
import argparse
import csv
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D
from matplotlib.patches import Circle, Rectangle
import numpy as np


def render(source: Path, output: Path) -> None:
    with source.open(encoding="utf-8") as stream:
        rows = list(csv.DictReader(stream))
    traces = [row for row in rows if row["kind"] == "trace"]
    positions = np.asarray([[float(row[k]) for k in ("x", "y")] for row in traces])
    if not len(positions) or not np.all(np.isfinite(positions)):
        raise ValueError("Finite native positions are required")
    padding = max(float(row["radius"]) for row in traces) * 1.5
    low_view, high_view = positions.min(axis=0) - padding, positions.max(axis=0) + padding
    fig, axes = plt.subplots(1, 2, figsize=(13, 7), facecolor="#f4f7fa")
    colors = ("#df8525", "#087f95")
    for direction, ax in enumerate(axes):
        selected = [row for row in rows if int(row["reverse"]) == direction]
        bounds = {}
        for kind in ("wall", "gap"):
            corners = [r for r in selected if r["kind"] == kind]
            if len(corners) != 2:
                raise ValueError("Two native geometry corners are required per shape")
            bounds[kind] = np.asarray([[float(r[k]) for k in ("x", "y", "z")] for r in corners])
        wall, gap = bounds["wall"], bounds["gap"]
        for low, high in ((wall[0, 1], gap[0, 1]), (gap[1, 1], wall[1, 1])):
            ax.add_patch(Rectangle((wall[0, 0], low), wall[1, 0] - wall[0, 0], high - low,
                                   facecolor="#66788a", edgecolor="none"))
        for agent, color in enumerate(colors):
            track = [r for r in selected if r["kind"] == "trace" and int(r["agent"]) == agent]
            data = np.asarray([[float(r[k]) for k in ("seconds", "x", "y", "z", "radius")]
                               for r in track])
            if len(data) < 2 or not np.all(np.isfinite(data)) or np.any(np.diff(data[:, 0]) <= 0):
                raise ValueError("Finite executed traces with a monotonic clock are required")
            ax.plot(data[:, 1], data[:, 2], color=color, lw=2)
            for index in (0, -1):
                ax.add_patch(Circle(data[index, 1:3], data[index, 4], facecolor=color,
                                    edgecolor=color, alpha=.23))
            ax.scatter(*data[0, 1:3], color=color, s=35, marker="o")
            ax.scatter(*data[-1, 1:3], color=color, s=90, marker="*")
        ax.set(xlim=(low_view[0], high_view[0]), ylim=(low_view[1], high_view[1]), xlabel="X (m)", ylabel="Y (m)",
               title="Aller" if not direction else "Retour")
        ax.set_aspect("equal", adjustable="box")
        ax.grid(alpha=.18)
    fig.suptitle("Affectation selon le gabarit · 4 arrivées physiques", fontsize=18)
    fig.legend(handles=[
        Line2D([], [], color=colors[0], lw=3, label="Orange : grand agent, place avant le mur"),
        Line2D([], [], color=colors[1], lw=3, label="Bleu : petit agent, passage traversé"),
        Line2D([], [], color="#66788a", lw=6, label="Gris : voxels du mur"),
        Line2D([], [], color="#66788a", marker="o", ls="", label="Rond : premier pas"),
        Line2D([], [], color="#66788a", marker="*", ls="", label="Étoile : arrivée"),
        Line2D([], [], color="#66788a", marker="o", alpha=.3, ms=14, ls="", label="Disque : rayon du corps"),
    ], loc="lower center", ncol=2, frameon=False)
    fig.subplots_adjust(left=.06, right=.98, top=.86, bottom=.23, wspace=.2)
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=150)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    render(args.source, args.output)
