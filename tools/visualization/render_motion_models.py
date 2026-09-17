"""Draw native motion-model traces; Python does not integrate or simulate dynamics."""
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
    parser.add_argument("--configuration", required=True)
    args = parser.parse_args()
    traces = {}
    with args.input.open(encoding="utf-8", newline="") as stream:
        for row in csv.DictReader(stream):
            traces.setdefault(row["model"], []).append(
                [float(row[key]) for key in ("seconds", "x", "y", "z", "speed")])
    if set(traces) != {"vehicle", "six-dof"}:
        raise ValueError("Expected vehicle and six-dof native traces")
    traces = {key: np.asarray(values) for key, values in traces.items()}
    for values in traces.values():
        if not np.isfinite(values).all() or np.any(np.diff(values[:, 0]) <= 0):
            raise ValueError("Invalid native trace values or timestamps")
    points = np.concatenate([values[:, 1:4] for values in traces.values()])
    center = (points.min(axis=0) + points.max(axis=0)) / 2
    half = max(float(np.ptp(points, axis=0).max()) * .55, .001)
    figure = plt.figure(figsize=(13, 6.5), facecolor="#f4f7fa", layout="constrained")
    space = figure.add_subplot(121, projection="3d")
    speed = figure.add_subplot(122)
    labels = {"vehicle": "Véhicule · dynamique à roues", "six-dof": "6-DoF · dynamique spatiale"}
    colors = {"vehicle": "#d88a22", "six-dof": "#1689a1"}
    for key, values in traces.items():
        space.plot(*values[:, 1:4].T, color=colors[key], lw=2.5)
        speed.plot(values[:, 0], values[:, 4], color=colors[key], lw=2.5, label=labels[key])
    space.set(xlabel="X (m)", ylabel="Y (m)", zlabel="Z (m)", title="Positions · même échelle sur les axes")
    space.set_xlim(center[0] - half, center[0] + half)
    space.set_ylim(center[1] - half, center[1] + half)
    space.set_zlim(center[2] - half, center[2] + half)
    space.set_box_aspect((1, 1, 1))
    space.view_init(elev=26, azim=-64)
    speed.set(xlabel="Temps simulé (s)", ylabel="Vitesse (m/s)", title="Vitesses mesurées")
    speed.grid(alpha=.2)
    speed.legend(loc="upper left", fontsize=10)
    figure.suptitle("Modèles de mouvement natifs", fontsize=20, fontweight="bold")
    figure.supxlabel(args.configuration, fontsize=10)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    figure.savefig(args.output, dpi=160, bbox_inches="tight", pad_inches=.2)
    plt.close(figure)


if __name__ == "__main__":
    main()
