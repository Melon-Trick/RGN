#!/usr/bin/env python3
"""Compare native controller CSV traces on an external terrain, preserving world scale."""
import argparse
import csv
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D
from mpl_toolkits.mplot3d.art3d import Poly3DCollection
import numpy as np


def load(path):
    traces, terrain, outcomes = {}, {}, {}
    with path.open(encoding="utf-8") as source:
        for row in csv.reader(source):
            kind, case = row[0], int(row[1])
            if kind == "step":
                traces.setdefault(case, []).append([float(value) for value in row[2:]])
            elif kind == "triangle":
                terrain.setdefault(case, []).append(np.asarray(row[3:], dtype=float).reshape(3, 3))
            elif kind == "result":
                outcomes[case] = (row[2], float(row[3]))
    return {key: np.asarray(value) for key, value in traces.items()}, terrain, outcomes


def render(before, after, output, step):
    old, _, old_results = load(before)
    new, terrain, results = load(after)
    if set(old) != set(new) or not new or step <= 0 or not np.isfinite(step):
        raise ValueError("Comparable native traces and a positive fixed step are required")
    cases = sorted(new)
    if any(key not in results or results[key][0] != "arrived" or key not in old_results for key in cases):
        raise ValueError("Native outcomes must certify candidate arrivals")
    if any(len(new[key]) < 2 or not np.all(new[key][:, 10] == 1) for key in cases):
        raise ValueError("The candidate must contain valid executed commands")
    positions = np.concatenate([trace[:, 1:4] for trace in (*old.values(), *new.values())])
    low, high = positions.min(axis=0) - (2, 2, 1), positions.max(axis=0) + (2, 2, 1)
    rows = (len(cases) + 1) // 2
    fig = plt.figure(figsize=(14, rows * 5.7), facecolor="#f4f6f8")
    for panel, key in enumerate(cases, 1):
        axis = fig.add_subplot(rows, 2, panel, projection="3d")
        triangles = [triangle for triangle in terrain.get(key // 2, [])
                     if np.all(triangle.max(axis=0) >= low) and np.all(triangle.min(axis=0) <= high)]
        axis.add_collection3d(Poly3DCollection(
            triangles, facecolor="#8093a3", edgecolor="#738593", alpha=.12, linewidth=.12))
        for trace, color, style in ((old[key], "#d97c20", "--"), (new[key], "#078d9b", "-")):
            axis.plot(*trace[:, 1:4].T, color=color, linestyle=style, linewidth=2.3)
        failed = old_results[key][0] == "refused"
        if failed:
            axis.scatter(*old[key][-1, 1:4], marker="x", color="#d23b50", s=65, linewidth=2.5)
        axis.scatter(*new[key][0, 1:4], color="#078d9b", s=30)
        axis.scatter(*new[key][-1, 1:4], color="#078d9b", marker="*", s=80)
        duration = (new[key][-1, 0] + 1) * step
        phase = "Terrain initial" if key // 2 == 0 else "Terrain modifié"
        direction = "aller" if key % 2 == 0 else "retour"
        cost = results[key][1] * 1000 / len(new[key])
        axis.set_title(f"{phase} · {direction}\nAvant : {'refus' if failed else 'arrivée'} · Après : {duration:.2f} s\nCalcul du suivi : {cost:.1f} µs/pas", fontsize=11)
        axis.set(xlim=(low[0], high[0]), ylim=(low[1], high[1]), zlim=(low[2], high[2]),
                 xlabel="X (m)", ylabel="Y (m)", zlabel="Z (m)")
        axis.set_box_aspect(high - low)
        axis.view_init(elev=45, azim=-57)
    fig.legend(handles=[
        Line2D([], [], color="#8093a3", lw=4, label="Gris : terrain source"),
        Line2D([], [], color="#d97c20", ls="--", lw=2, label="Orange : mouvement avant"),
        Line2D([], [], color="#078d9b", lw=2, label="Bleu : mouvement corrigé"),
        Line2D([], [], color="#d23b50", marker="x", ls="", label="Croix : commande refusée"),
        Line2D([], [], color="#078d9b", marker="o", ls="", label="Rond : départ"),
        Line2D([], [], color="#078d9b", marker="*", ls="", label="Étoile : fin du suivi")],
        loc="lower center", ncol=3, frameon=False)
    fig.subplots_adjust(top=.94, bottom=.08, left=.02, right=.97, hspace=.14, wspace=.06)
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=135)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before", type=Path)
    parser.add_argument("after", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--step", type=float, required=True)
    args = parser.parse_args()
    render(args.before, args.after, args.output, args.step)
