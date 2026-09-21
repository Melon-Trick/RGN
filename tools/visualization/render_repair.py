"""Render the native replan-api CSV; never recompute paths."""
import argparse
import csv
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from mpl_toolkits.mplot3d.art3d import Poly3DCollection


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--configuration", required=True)
    args = parser.parse_args()
    with args.input.open(encoding="utf-8", newline="") as stream:
        rows = list(csv.DictReader(stream))
    fig = plt.figure(figsize=(12, 8), layout="constrained", facecolor="#f4f7fa")
    fig.get_layout_engine().set(rect=(0, .12, 1, .88))
    vertices = np.array([[x, y, z] for x in (-.5, .5) for y in (-3, -.5) for z in (-1, 1)])
    faces = [vertices[i] for i in ([0, 1, 3, 2], [4, 5, 7, 6], [0, 1, 5, 4],
                                  [2, 3, 7, 6], [0, 2, 6, 4], [1, 3, 7, 5])]
    for column, level in enumerate((1, 2), 1):
        selected = [r for r in rows if int(r["level"]) == level]
        ax = fig.add_subplot(1, 2, column, projection="3d")
        ax.add_collection3d(Poly3DCollection(faces, facecolor="#d89a32", edgecolor="#b37618", alpha=.25))
        for route, color, style, label in ((0, "#9d5063", "--", "Ancien trajet"),
                                          (1, "#007f91", "-", "Trajet réparé")):
            points = np.array([[float(r[a]) for a in "xyz"] for r in selected if int(r["route"]) == route])
            ax.plot(*points.T, color=color, ls=style, lw=2, marker=".", label=label)
        ax.scatter(*points[0], marker="o", color="#007f91", s=35, label="Départ")
        ax.scatter(*points[-1], marker="*", color="#007f91", s=90, label="Arrivée")
        metrics = selected[0]
        title = "Réparation partielle" if level == 1 else "Recherche complète"
        ax.set_title(f"{title}\n{float(metrics['elapsed_ms']):.3f} ms · {metrics['searched_nodes']} nœuds\n"
                     f"{metrics['reused_points']} points réutilisés", fontsize=12)
        ax.set(xlim=(-4, 4), ylim=(-4, 4), zlim=(-4, 4), xlabel="X (m)", ylabel="Y (m)", zlabel="Z (m)")
        ax.set_box_aspect((1, 1, 1))
        ax.view_init(elev=30, azim=-65)
        if column == 1:
            handles, labels = ax.get_legend_handles_labels()
    fig.suptitle(f"Réparation après ajout d’un obstacle\n{args.configuration}", fontsize=16)
    fig.legend(handles, labels, loc="lower center", bbox_to_anchor=(.5, .055), ncol=4, fontsize=10)
    fig.text(.5, .025, "Orange : obstacle ajouté · pointillés : trajet invalidé · points : sommets du trajet",
             ha="center", fontsize=10)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(args.output, dpi=150)
    plt.close(fig)


if __name__ == "__main__":
    main()
