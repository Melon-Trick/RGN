"""Compare native stopping tails at a terrain corner; never recompute navigation."""

import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--configuration", required=True)
    args = parser.parse_args()
    before, after = [json.loads(path.read_text(encoding="utf-8"))
                     for path in (args.reference, args.candidate)]
    for key in ("scale", "wall", "forward", "up", "origin", "radius", "bend"):
        if before[key] != after[key]:
            raise ValueError(f"Changed fixture field: {key}")
    forward = np.asarray(before["forward"])
    side = np.cross(before["up"], forward)
    origin = np.asarray(before["origin"])
    paths = [(np.asarray(row["forecast"]) - origin) @ np.asarray([forward, side]).T * 1000
             for row in (before, after)]
    if not all(np.isfinite(path).all() for path in paths):
        raise ValueError("Non-finite native forecast")
    boundary = (before["wall"] - before["radius"]) * 1000
    points = np.concatenate(paths)
    minimum, maximum = points.min(axis=0), points.max(axis=0)
    minimum[0] = min(minimum[0], boundary)
    maximum[0] = max(maximum[0], boundary)
    margin = max(float(np.ptp(points, axis=0).max()) * .12, .01)
    fig, axes = plt.subplots(1, 2, figsize=(11, 3.3), constrained_layout=True)
    for axis, path, row, title in zip(axes, paths, (before, after),
                                     ("Avant : freinage conservé", "Après : détour certifié")):
        axis.axvspan(boundary, maximum[0] + margin, color="#d46a66", alpha=.16)
        axis.axvline(boundary, color="#a64b4b", linestyle=":", label="Limite des centres")
        axis.plot(path[:, 0], path[:, 1], ".-", color="#147b78", label="Prévision native")
        axis.scatter(*path[0], marker="+", color="#263849", label="Observation initiale")
        axis.set(xlim=(minimum[0] - margin, maximum[0] + margin),
                 ylim=(minimum[1] - margin, maximum[1] + margin),
                 xlabel="Axe de l’élan (mm)", ylabel="Vers le virage (mm)",
                 title=f"{title}\n{row['steps']} pas prévisionnels cumulés · {row['pair_checks']} checks de paires")
        axis.set_aspect("equal")
        axis.grid(alpha=.15)
        axis.legend(fontsize=8, loc="upper left")
    fig.suptitle("Refus du trajet par le terrain : un arrêt sûr peut admettre un détour")
    fig.supxlabel(args.configuration + "\nVert : centres jusqu’au repos · rouge : centres exclus par le rayon")
    args.output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(args.output, dpi=150)
    plt.close(fig)


if __name__ == "__main__":
    main()
