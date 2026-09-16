#!/usr/bin/env python3
"""Plot native steering-intent CSV output without recomputing navigation."""
from __future__ import annotations

import argparse
import csv
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.lines import Line2D

LABELS = ("Arrêt", "Rejoindre", "Arriver et freiner", "Fuir", "Poursuivre", "Esquiver", "Orbiter", "Suivre la vitesse")
COLORS = {"ORCA": "#c26a0c", "Context": "#007f93"}


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("csv", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    with args.csv.open(encoding="utf-8", newline="") as stream:
        rows = list(csv.DictReader(stream))
    if not rows:
        raise ValueError("native evidence is empty")
    points = np.array([[float(row[key]) for key in ("x", "y", "z")] for row in rows])
    low, high = points.min(axis=0), points.max(axis=0)
    centers = (low + high) * .5
    radius = max(float((high - low).max()) * .55, .5)
    fig = plt.figure(figsize=(13, 19), facecolor="#f3f6fa", layout="constrained")
    axes = fig.subplots(4, 2, subplot_kw={"projection": "3d"})
    for mode, ax in enumerate(axes.flat):
        maximum_speed = 0.0
        for solver, color in COLORS.items():
            selected = [row for row in rows if row["solver"] == solver and int(row["mode"]) == mode]
            if len(selected) != 240 or [int(row["frame"]) for row in selected] != list(range(240)):
                raise ValueError(f"incomplete native sequence: {solver}/{mode}")
            trajectory = np.array([[float(row[key]) for key in ("x", "y", "z")] for row in selected])
            maximum_speed = max(maximum_speed, max(float(row["speed"]) for row in selected))
            ax.plot(*trajectory.T, color=color, linewidth=2.2, alpha=.85)
            ax.scatter(*trajectory[-1], color=color, marker="o", s=24, depthshade=False)
        for axis, center in zip((ax.set_xlim, ax.set_ylim, ax.set_zlim), centers, strict=True):
            axis(center-radius, center+radius)
        ax.set_box_aspect((1, 1, 1))
        ax.view_init(elev=26, azim=-62)
        ax.set_xlabel("X (m)", labelpad=4)
        ax.set_ylabel("Y (m)", labelpad=4)
        ax.set_zlabel("Z (m)", labelpad=4)
        ax.locator_params(nbins=4)
        ax.set_title(f"{LABELS[mode]} · vitesse max. {maximum_speed:.2f} m/s", fontsize=13, pad=6)
        ax.set_facecolor("#f3f6fa")
    fig.suptitle("Intentions natives · espace libre · 240 pas de 0,05 s", fontsize=18, color="#18283b")
    fig.legend(handles=[Line2D([0], [0], color=COLORS["ORCA"], lw=3, label="ORCA : évitement réciproque"),
                        Line2D([0], [0], color=COLORS["Context"], lw=3, label="Contexte : choix local de vitesse"),
                        Line2D([0], [0], color="#42536c", marker="o", lw=0, label="Point : dernière position")],
               loc="outside lower center", ncol=3, frameon=False, fontsize=11)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(args.output, dpi=135)
    plt.close(fig)


if __name__ == "__main__":
    main()
