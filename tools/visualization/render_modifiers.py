"""Render native modifier-route exports without recomputing navigation."""
import argparse
import csv
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.patches import Rectangle
from mpl_toolkits.mplot3d.art3d import Poly3DCollection


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--configuration", required=True)
    args = parser.parse_args()
    with args.input.open(encoding="utf-8", newline="") as stream:
        rows = list(csv.DictReader(stream))
    first = rows[0]
    low, high = (np.array([float(first[f"{side}_{a}"]) for a in "xyz"]) for side in ("min", "max"))
    vertices = np.array([[x, y, z] for x in (low[0], high[0]) for y in (low[1], high[1]) for z in (low[2], high[2])])
    faces = [vertices[idx] for idx in ([0, 1, 3, 2], [4, 5, 7, 6], [0, 1, 5, 4], [2, 3, 7, 6], [0, 2, 6, 4], [1, 3, 7, 5])]
    fig = plt.figure(figsize=(12, 10), layout="constrained", facecolor="#f4f7fa")
    for direction in (0, 1):
        top = fig.add_subplot(2, 2, direction + 1)
        space = fig.add_subplot(2, 2, direction + 3, projection="3d")
        top.add_patch(Rectangle(low[:2], *(high - low)[:2], color="#dc9319", alpha=.22,
                                label=f"Zone orange : coût ×{float(first['multiplier']):g}"))
        space.add_collection3d(Poly3DCollection(faces, facecolor="#dc9319", edgecolor="#dc9319", alpha=.1))
        for route, color, label in ((0, "#6f7d89", "Sans zone"), (1, "#007f91", "Politique commune · A*")):
            selected = [r for r in rows if int(r["direction"]) == direction and int(r["route"]) == route]
            points = np.array([[float(r[a]) for a in "xyz"] for r in selected])
            length, cost = float(selected[0]["length"]), float(selected[0]["cost"])
            top.plot(*points[:, :2].T, color=color, lw=2, marker=".", label=f"{label} : {length:.2f} m · coût {cost:.2f}")
            space.plot(*points.T, color=color, lw=2, marker=".")
        start, goal = points[[0, -1]]
        top.scatter(*start[:2], marker="o", color="#007f91", zorder=10)
        top.scatter(*goal[:2], marker="*", color="#007f91", s=110, zorder=10)
        top.set(title="Aller" if direction == 0 else "Retour", xlim=(0, 12), ylim=(0, 6), xlabel="X (m)", ylabel="Y (m)")
        top.set_aspect("equal")
        top.grid(alpha=.2)
        top.legend(fontsize=8, loc="upper center")
        space.set(xlim=(0, 12), ylim=(0, 6), zlim=(0, 3), xlabel="X (m)", ylabel="Y (m)", zlabel="Z (m)")
        space.set_box_aspect((12, 6, 3))
        space.view_init(elev=30, azim=-65)
    fig.suptitle(f"Zones de coût · trajets natifs\n{args.configuration}", fontsize=17)
    fig.supxlabel("Points : sommets du trajet · rond : départ · étoile : arrivée", fontsize=10)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(args.output, dpi=150)
    plt.close(fig)


if __name__ == "__main__":
    main()
