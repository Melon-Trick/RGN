"""Compare native Ground comfort captures produced by ground-trajectory's second output."""

import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.collections import PolyCollection
import numpy as np


def read_capture(path):
    records = [json.loads(line) for line in path.read_text(encoding="utf-8").splitlines()]
    indexed = {}
    for row in records:
        key = (round(row["scale"], 5), row["corner"], row["boundary"], row["reverse"])
        points = np.asarray(row["samples"])
        if key in indexed or points.shape != (257, 3) or not np.isfinite(points).all():
            raise ValueError(f"Invalid or duplicate native capture: {key}")
        indexed[key] = row
    expected = {(scale, turn, boundary, reverse) for scale in (.1, 1., 10.)
                for turn, boundary in ((False, False), (True, False), (False, True))
                for reverse in (False, True)}
    if indexed.keys() != expected:
        raise ValueError("Expected both directions and three scales for the wall, corner and boundary endpoints")
    return indexed


def render(reference, candidate, output):
    before, after = read_capture(reference), read_capture(candidate)
    background, ink, orange, teal = "#f4f7fb", "#203246", "#c57b16", "#00879a"
    plt.rcParams.update({"font.family": "DejaVu Sans", "font.size": 11})
    fig, axes = plt.subplots(1, 3, figsize=(19, 8), facecolor=background)
    fig.subplots_adjust(left=.07, right=.97, bottom=.24, top=.83, wspace=.24)
    fig.suptitle("Confort Ground · marge aux bords", fontsize=24, weight="bold", color=ink)
    for axis, (corner, boundary) in zip(axes, ((False, False), (True, False), (False, True))):
        old, new = before[(1., corner, boundary, False)], after[(1., corner, boundary, False)]
        triangles = np.asarray(new["triangles"])
        axis.add_collection(PolyCollection(triangles[:, :, :2], facecolor="#dce5ee",
                                          edgecolor="#9bacbe", lw=.7,
                                          label="Maillage · surface autorisée"))
        for row, color, label in ((old, orange, "Avant · ancien calcul de marge"),
                                  (new, teal, "Après · marge latérale")):
            points = np.asarray(row["samples"])
            axis.plot(points[:, 0], points[:, 1], lw=2.8, color=color, label=label)
        points = np.asarray(new["samples"])
        axis.scatter(points[[0, -1], 0], points[[0, -1], 1], c=ink, s=28, zorder=5,
                     label="Points · départ et arrivée")
        axis.set(title="Virage intérieur" if corner else "Endpoints sur le bord" if boundary else "Trajet près du bord",
                 xlabel="X (m)", ylabel="Y (m)", xlim=(-.25, 6.25), ylim=(-.25, 6.25))
        axis.set_aspect("equal")
        axis.grid(alpha=.2)
        if corner:
            clearances = [np.min(np.linalg.norm(np.asarray(row["samples"])[:, :2] - [2, 2], axis=1))
                          for row in (old, new)]
            metric = f"Distance au coin : {clearances[0]:.2f} → {clearances[1]:.2f} m"
        else:
            metric = f"Écart à mi-trajet : {old['samples'][128][1]:.2f} → {new['samples'][128][1]:.2f} m"
        axis.text(.0, -.18, metric + f"\nLongueur : {old['length']:.2f} → {new['length']:.2f} m"
                  + f"\nCalcul : {old['build_ms']:.3f} → {new['build_ms']:.3f} ms",
                  transform=axis.transAxes, fontsize=10, color=ink)
    handles, labels = axes[0].get_legend_handles_labels()
    fig.legend(handles, labels, loc="lower left", bbox_to_anchor=(.055, .045),
               ncol=2, frameon=False, fontsize=10)
    fig.text(.07, .025, "Release · Windows ARM64", fontsize=9, color="#61728a")
    fig.savefig(output, dpi=150, facecolor=background)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    render(args.reference, args.candidate, args.output)
