"""Compare native editor reports: fitted geometry and executed parkour speed."""

import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.collections import PolyCollection
import numpy as np


def read(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("slalom-before", "slalom-after", "parkour-before", "parkour-after"):
        parser.add_argument("--" + name, type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--configuration", required=True)
    args = parser.parse_args()
    before, after = read(args.slalom_before), read(args.slalom_after)
    old_jump, new_jump = read(args.parkour_before), read(args.parkour_after)
    fig, axes = plt.subplots(1, 2, figsize=(14, 8), layout="constrained", facecolor="#f4f7fa")
    colors = ("#c77714", "#007e91")
    triangles = np.asarray(after["source_geometry"])
    obstacles = triangles[triangles[:, :, 2].max(axis=1) > .2]
    axes[0].add_collection(PolyCollection(obstacles[:, :, :2], color="#cad2db", alpha=.4))
    for report, color, label in zip((before, after), colors, ("Hermite + recherche directionnelle", "Catmull–Rom + gradient")):
        actor = report["agents"][0]
        for index, curve in enumerate(actor["curves"]):
            points = np.asarray(curve)
            axes[0].plot(points[:, 0], points[:, 1], color=color, lw=2,
                         label=label if index == 0 else None)
    actor = after["agents"][0]
    trail = np.asarray(actor["trail"])
    axes[0].plot(trail[:, 0], trail[:, 1], "--", color="#263e59", lw=.9, label="Pointillé : déplacement exécuté")
    axes[0].scatter(*trail[0, :2], color="#263e59", marker="o", zorder=5)
    axes[0].scatter(*trail[-1, :2], color="#263e59", marker="*", zorder=5)
    axes[0].set(xlim=(-15, 15), ylim=(-24, 24), xlabel="X (m)", ylabel="Y (m)",
                title="Slalom · courbes calculées")
    axes[0].set_aspect("equal")
    axes[0].legend(loc="upper left", fontsize=8)
    metrics = []
    for report, color, label in zip((old_jump, new_jump), colors, ("Avant", "Après")):
        actor = report["agents"][0]
        points = np.asarray(actor["trail"])
        dt = report["time_step_s"]
        speed = np.linalg.norm(np.diff(points, axis=0), axis=1) / dt
        axes[1].plot(np.arange(1, len(points)) * dt, speed, color=color, label=label)
        metrics.append(f"{label} : arrivée {actor['arrival_s']:.2f} s · ralenti {actor['slow_s']:.2f} s")
    axes[1].set(xlabel="Temps simulé (s)", ylabel="Vitesse exécutée (m/s)",
                title="Parkour · trois sauts\n" + "\n".join(metrics))
    axes[1].legend()
    for axis in axes:
        axis.grid(alpha=.18)
    first, last = before["agents"][0], after["agents"][0]
    fig.suptitle("Lissage et approche des sauts", fontsize=20, fontweight="bold")
    fig.supxlabel(f"{args.configuration} · Slalom : énergie de courbure {first['curve_bending_energy_m_inv']:.2f} → "
                  f"{last['curve_bending_energy_m_inv']:.2f} m⁻¹ · courbure max. "
                  f"{first['curve_maximum_curvature_m_inv']:.2f} → {last['curve_maximum_curvature_m_inv']:.2f} m⁻¹",
                  fontsize=10)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(args.output, dpi=160)
    plt.close(fig)


if __name__ == "__main__":
    main()
