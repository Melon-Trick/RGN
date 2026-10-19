"""Render native layout output and an independently checked geometric packing witness."""
import argparse
import csv
import math
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Circle


def render(source, output):
    with source.open(encoding="utf-8", newline="") as stream:
        rows = list(csv.DictReader(stream))
    region, = [row for row in rows if row["kind"] == "region"]
    cx, cy, radius = (float(region[key]) for key in ("x", "y", "tolerance"))
    groups = [[row for row in rows if row["kind"] == kind]
              for kind in ("native", "witness")]
    total = len(groups[1])
    fig, axes = plt.subplots(1, 2, figsize=(10, 5.5), sharex=True, sharey=True)
    for ax, points, title in zip(axes, groups, ("Grille native", "Temoin geometrique")):
        ax.add_patch(Circle((0, 0), radius, fill=False, color="#687787", ls="--"))
        extent = 0
        for row in points:
            x, y, tolerance = (float(row[key]) for key in ("x", "y", "tolerance"))
            x, y = x - cx, y - cy
            extent = max(extent, math.hypot(x, y) + tolerance)
            ax.add_patch(Circle((x, y), tolerance, facecolor="#278caa", alpha=.5))
        ax.set_title(f"{title} : {len(points)}/{total}\nRayon requis : {extent:.3f} m")
        ax.set_aspect("equal")
        ax.set_xlim(-radius * 1.1, radius * 1.1)
        ax.set_ylim(-radius * 1.1, radius * 1.1)
        ax.set_xlabel("X relatif (m)")
    axes[0].set_ylabel("Y relatif (m)")
    fig.suptitle("Meme region et precision ; aucune route ni execution qualifiee")
    fig.text(.5, .025, "Pointilles : region demandee | Disques bleus : sous-regions contenues",
             ha="center")
    fig.tight_layout(rect=(0, .13, 1, .94))
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=160)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--geometry", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    render(args.geometry, args.output)
