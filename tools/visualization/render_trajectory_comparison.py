"""Compare curves exported by native tests; no navigation or fitting runs in Python."""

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
    parser.add_argument("--builtin-label", default="Arrondi intégré")
    parser.add_argument("--host-label", default="Algorithme hôte")
    parser.add_argument("--endpoint-label", default="Points fixes : départ / arrivée")
    parser.add_argument("--title", default="Lissage natif · endpoints conservés")
    parser.add_argument("--upper-y", type=float, help="Optional upper bound of the body centre")
    args = parser.parse_args()
    curves, lengths = {}, {}
    with args.input.open(encoding="utf-8", newline="") as stream:
        for row in csv.DictReader(stream):
            name = row["curve"]
            curves.setdefault(name, []).append([float(row[axis]) for axis in ("x", "y", "z")])
            lengths[name] = float(row["length"])
    if set(curves) != {"builtin", "host"}:
        raise ValueError("Expected both native curves: builtin and host")
    points = {name: np.asarray(values) for name, values in curves.items()}
    combined = np.concatenate(list(points.values()))
    if not np.isfinite(combined).all():
        raise ValueError("Non-finite native output")
    center = (combined.min(axis=0) + combined.max(axis=0)) * .5
    half = max(float(np.ptp(combined, axis=0).max()) * .55, .001)
    fig = plt.figure(figsize=(12, 6), facecolor="#f4f7fa", layout="constrained")
    top = fig.add_subplot(121)
    space = fig.add_subplot(122, projection="3d")
    labels = {"builtin": args.builtin_label, "host": args.host_label}
    colors = {"builtin": "#d88a22", "host": "#1689a1"}
    for name, path in points.items():
        label = f"{labels[name]} · {lengths[name]:.2f} m"
        top.plot(path[:, 0], path[:, 1], color=colors[name], lw=2.5, label=label)
        space.plot(*path.T, color=colors[name], lw=2.5)
    endpoints = points["builtin"][[0, -1]]
    if args.upper_y is not None:
        if not np.isfinite(args.upper_y):
            raise ValueError("Expected a finite centre bound")
        top.axhline(args.upper_y, color="#6c7680", linestyle=":", label="Limite du centre")
    top.scatter(endpoints[:, 0], endpoints[:, 1], color="#273b4d", s=35, label=args.endpoint_label)
    space.scatter(*endpoints.T, color="#273b4d", s=35)
    for axis in (top, space):
        axis.set_xlabel("X (m)")
        axis.set_ylabel("Y (m)")
        axis.set_xlim(center[0] - half, center[0] + half)
        axis.set_ylim(center[1] - half, center[1] + half)
    top.set_aspect("equal")
    top.grid(alpha=.2)
    top.legend(loc="upper left", fontsize=9)
    space.set_zlim(center[2] - half, center[2] + half)
    space.set_zlabel("Z (m)")
    space.set_box_aspect((1, 1, 1))
    space.view_init(elev=28, azim=-64)
    top.set_title("Vue de dessus")
    space.set_title("Vue 3D · échelle identique")
    fig.suptitle(args.title, fontsize=18, fontweight="bold")
    fig.supxlabel(args.configuration, fontsize=10)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(args.output, dpi=160, bbox_inches="tight", pad_inches=.2)
    plt.close(fig)


if __name__ == "__main__":
    main()
