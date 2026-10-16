"""Plot measured native stopping forecasts in their intrinsic motion plane."""
import argparse
import json
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Circle
import numpy as np


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    rows = [json.loads(p.read_text(encoding="utf-8"))[0]
            for p in (args.reference, args.candidate)]
    first = rows[0]
    origin = np.asarray(first["origin"])
    forward = np.asarray(first["forward"])
    side = np.cross(forward, first["up"])
    basis = np.asarray([forward, side]).T
    project = lambda points: (np.asarray(points) - origin) @ basis
    obstacles = project(first["obstacles"])
    radius = first["radius"]
    fig, axes = plt.subplots(1, 3, figsize=(13, 4.8), constrained_layout=True)
    for axis, row, title in zip(axes, rows, ("Avant", "Après : recul depuis le repos")):
        assert all(row[k] == first[k] for k in ("origin", "forward", "up", "obstacles", "radius"))
        for center in obstacles:
            axis.add_patch(Circle(center, radius, color="#c45252", alpha=.7))
            axis.add_patch(Circle(center, 2 * radius, fill=False, color="#c45252", linestyle=":"))
        trail = project(row["forecast"])
        axis.add_patch(Circle((0, 0), radius, color="#4285ae", alpha=.5))
        axis.plot(trail[:, 0], trail[:, 1], color="#147b78", marker=".")
        axis.scatter(0, 0, color="#172a3a", marker="+", s=80)
        command = np.asarray(row["command"]) @ basis
        axis.set(title=f"{title}\nCommande avant : {command[0]:.5f} m/s",
                 xlabel="Avant (m)", ylabel="Côté (m)",
                 xlim=(-3 * radius, 3 * radius), ylim=(-3 * radius, 3 * radius))
        axis.set_aspect("equal")
        axis.grid(alpha=.15)
    trail = project(rows[1]["forecast"]) * 1000
    axes[2].plot(trail[:, 0], trail[:, 1], "o-", color="#147b78", markersize=3)
    axes[2].scatter(0, 0, color="#172a3a", marker="+", s=80)
    axes[2].set(title=f"Prévision agrandie · {len(trail)} points\n"
                      f"{rows[1]['forecast_steps']} pas · {rows[1]['pair_checks']} contrôles de paires",
                xlabel="Avant (mm)", ylabel="Côté (mm)")
    axes[2].set_aspect("equal", adjustable="datalim")
    axes[2].grid(alpha=.15)
    fig.suptitle("Échappement local : une trajectoire d’arrêt sûre, sans garantie d’arrivée")
    fig.supxlabel("Bleu : corps mobile · rouge : voisins fixes · pointillés : exclusion du centre\n"
                  "Vert : prévision native · croix : position initiale · mêmes échelles sur les deux vues")
    args.output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(args.output, dpi=150)
    plt.close(fig)


if __name__ == "__main__":
    main()
