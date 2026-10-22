"""Render actual native composition traces; radii and clocks come from the CSV.

The native contract independently checks complete continuous sphere sweeps.
This plot is a projection and a second swept-distance calculation, not terrain
or external-physics certification. Selects turn=0/order=forward/count=6 only;
other admitted variants stay in the retained source trace.
"""
import argparse
import csv
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


def cases(source):
    grouped = {}
    with source.open(encoding="utf-8", newline="") as stream:
        for row in csv.DictReader(stream):
            if int(row["turn"]) or int(row["reverse"]) or int(row["count"]) != 6:
                continue
            scale = float(row["scale"])
            grouped.setdefault(scale, []).append(row)
    if not grouped:
        raise ValueError("No complete dense forward native trace")
    return grouped


def measured(rows):
    by_frame = {}
    for row in rows:
        by_frame.setdefault(int(row["frame"]), []).append(row)
    frames = sorted(by_frame)
    if frames != list(range(len(frames))):
        raise ValueError("Incomplete frame sequence")
    positions, seconds = [], []
    radii = None
    for frame in frames:
        members = sorted(by_frame[frame], key=lambda row: int(row["agent"]))
        if len(members) != 6:
            raise ValueError("Incomplete host frame")
        positions.append([[float(row[key]) for key in ("x", "y", "z")] for row in members])
        seconds.append(float(members[0]["seconds"]))
        current_radii = np.array([float(row["radius"]) for row in members])
        if radii is not None and not np.array_equal(radii, current_radii):
            raise ValueError("Body changes inside the captured journey")
        radii = current_radii
    points = np.array(positions)
    gaps = []
    for before, after in zip(points, points[1:]):
        gap = float("inf")
        for first in range(len(before)):
            for second in range(first + 1, len(before)):
                origin = before[first] - before[second]
                direction = after[first] - after[second] - origin
                length = np.dot(direction, direction)
                quantum = np.clip(-np.dot(origin, direction) / length, 0, 1) if length else 0
                gap = min(gap, np.linalg.norm(origin + quantum * direction) - radii[first] - radii[second])
        gaps.append(gap)
    return points, np.array(seconds), np.array(gaps)


def render(source, output):
    grouped = cases(source)
    scales = sorted(grouped)
    figure, axes = plt.subplots(2, len(scales), figsize=(13, 7), squeeze=False)
    all_positions = []
    maximum_seconds = 0
    maximum_gap = 0
    for column, scale in enumerate(scales):
        points, seconds, gaps = measured(grouped[scale])
        all_positions.append(points)
        maximum_gap = max(maximum_gap, float(gaps.max()))
        maximum_seconds = max(maximum_seconds, seconds[-1])
        axis = axes[0, column]
        for agent in range(points.shape[1]):
            color = plt.get_cmap("tab10")(agent)
            axis.plot(points[:, agent, 0], points[:, agent, 1], color=color, linewidth=1.5)
            axis.scatter(*points[0, agent, :2], color=color, marker="o", s=25)
            axis.scatter(*points[-1, agent, :2], color=color, marker="*", s=70)
        axis.set_title(f"Échelle {scale:g} · 6 arrivées")
        axis.set_aspect("equal", adjustable="box")
        axis.set_xlabel("X · m")
        axis.set_ylabel("Y · m")
        axis.grid(alpha=.2)
        lower = axes[1, column]
        lower.plot(seconds[1:], gaps, color="#235ca4")
        lower.axhline(0, color="#b62d36", linestyle="--", linewidth=1)
        lower.set_title(f"Écart balayé min. {gaps.min():.3f} m")
        lower.set_xlabel("Temps natif · s")
        lower.set_ylabel("Séparation des sphères · m")
        lower.grid(alpha=.2)
    minimum = min(float(points[:, :, :2].min()) for points in all_positions) - 1
    maximum = max(float(points[:, :, :2].max()) for points in all_positions) + 1
    for axis in axes[0]:
        axis.set_xlim(minimum, maximum)
        axis.set_ylim(minimum, maximum)
    for axis in axes[1]:
        axis.set_xlim(0, maximum_seconds)
        axis.set_ylim(-.05, maximum_gap * 1.05)
    figure.suptitle("Composition Ground · CBS borné 1,5 · observations natives mesurées\n"
                    "Ronds : départs · étoiles : dernières poses arrivées · pointillé : contact")
    figure.tight_layout(rect=(0, 0, 1, .92))
    figure.savefig(output, dpi=150)
    plt.close(figure)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    render(args.source, args.output)
