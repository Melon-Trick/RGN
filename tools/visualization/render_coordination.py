"""Render the admitted schedules and measured separations from the native coordination test."""

import argparse
import csv
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    with args.input.open(newline="") as stream:
        rows = list(csv.DictReader(stream))
    if not rows:
        raise ValueError("Missing native schedule evidence")
    data = {key: np.asarray([float(row[key]) for row in rows]) for key in rows[0]}
    fig, (space, separation) = plt.subplots(1, 2, figsize=(12, 5), layout="constrained",
                                          facecolor="#f4f7fa")
    colors = ["#da851a", "#058c9b"]
    for prefix, color, label in zip(("a", "b"), colors, ("Agent A : départ immédiat", "Agent B : départ différé")):
        space.plot(data[prefix + "x"], data[prefix + "y"], lw=3, color=color, label=label)
        space.scatter(data[prefix + "x"][0], data[prefix + "y"][0], color=color, s=50)
        # Show actual positions at the instant of closest approach.
        nearest = np.argmin(data["separation"])
        space.add_patch(plt.Circle((data[prefix + "x"][nearest], data[prefix + "y"][nearest]),
                                   .25, facecolor=color, edgecolor=color, alpha=.4))
    space.set(xlabel="X (m)", ylabel="Y (m)", title="Croisement · corps au passage le plus proche",
              xlim=(-2.5, 2.5), ylim=(-2.5, 2.5))
    space.set_aspect("equal")
    space.legend(loc="lower right", fontsize=9)
    separation.plot(data["seconds"], data["separation"], color="#243f63", lw=2,
                    label="Distance entre les deux centres")
    separation.axhline(.5, color="#c94157", ls="--", label="Contact : somme des rayons (0,50 m)")
    separation.set(xlabel="Temps simulé (s)", ylabel="Distance (m)", ylim=(0, None),
                   title=f"Départ de B retardé de {data['delay'][0]:.2f} s")
    separation.legend(fontsize=9)
    for axis in (space, separation):
        axis.grid(alpha=.2)
    fig.suptitle("Réservations espace-temps · trajectoires natives", fontsize=17)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(args.output, dpi=150)
    plt.close(fig)


if __name__ == "__main__":
    main()
