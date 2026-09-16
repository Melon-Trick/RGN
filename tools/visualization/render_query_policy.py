"""Render only paths exported by the native query-policy contract test."""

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
    paths = {}
    with args.input.open(newline="") as stream:
        for row in csv.DictReader(stream):
            paths.setdefault(int(row["algorithm"]), []).append(
                [float(row[axis]) for axis in ("x", "y", "z")])
    if set(paths) != {-1, 0, 1, 2, 3, 4}:
        raise ValueError("Native output must contain the baseline and all five successful searches")
    paths = {key: np.asarray(points) for key, points in paths.items()}
    fig = plt.figure(figsize=(13, 8), facecolor="#f4f7fa", layout="constrained")
    top = fig.add_subplot(121)
    space = fig.add_subplot(122, projection="3d")
    names = {-1: "Sans filtre", 0: "A*", 1: "Theta*", 2: "Lazy Theta*", 3: "Cinématique", 4: "Dijkstra"}
    colors = {-1: "#8797a8", 0: "#e49419", 1: "#2b64d8", 2: "#138f9b", 3: "#9236aa", 4: "#208542"}
    top.plot([0, 0], [-4, 1.25], color="#d44757", lw=5, label="Rouge : franchissement interdit")
    top.plot([0, 0], [1.25, 4], color="#9ec9aa", lw=5, label="Vert pâle : passage autorisé")
    space.add_collection3d(Poly3DCollection(
        [[(0, -4, -4), (0, 1.25, -4), (0, 1.25, 4), (0, -4, 4)]],
        facecolor="#d44757", alpha=.16, edgecolor="#d44757"))
    for key, points in paths.items():
        length = np.linalg.norm(np.diff(points, axis=0), axis=1).sum()
        style = "--" if key == -1 else "-"
        top.plot(points[:, 0], points[:, 1], style, color=colors[key], lw=1.8,
                 label=f"{names[key]} : {length:.2f} m")
        space.plot(*points.T, style, color=colors[key], lw=1.8)
    for axis in (top, space):
        axis.set(xlim=(-4, 4), ylim=(-4, 4), xlabel="X (m)", ylabel="Y (m)")
    top.set_aspect("equal")
    top.grid(alpha=.2)
    space.set(zlim=(-4, 4), zlabel="Z (m)")
    space.set_box_aspect((1, 1, 1))
    space.view_init(elev=25, azim=-55)
    start, goal = paths[-1][[0, -1]]
    top.scatter([start[0], goal[0]], [start[1], goal[1]], color="#152e45", zorder=10)
    top.annotate("Départ", start[:2], xytext=(-13, -20), textcoords="offset points")
    top.annotate("Arrivée", goal[:2], xytext=(-13, -20), textcoords="offset points")
    top.legend(loc="upper left", fontsize=9)
    fig.suptitle(f"Filtre spatial · passage imposé\n{args.configuration}", fontsize=18)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(args.output, dpi=160, bbox_inches="tight", pad_inches=.2)
    plt.close(fig)


if __name__ == "__main__":
    main()
