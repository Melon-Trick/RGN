"""Render the edited-volume physical replay exported by reservation-replan tests."""

import argparse
import csv
import re
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.lines import Line2D
from mpl_toolkits.mplot3d.art3d import Poly3DCollection


def render(source, output, log, environment):
    with source.open(encoding="utf-8") as stream:
        rows = list(csv.DictReader(stream))
    colors = ("#00879a", "#ce811e")
    fig = plt.figure(figsize=(14, 9), facecolor="#f4f7fa")
    fig.subplots_adjust(top=.83, bottom=.19, wspace=.4)
    view = fig.add_subplot(121, projection="3d")
    speed = fig.add_subplot(122)
    bounds = np.asarray([[float(row[k]) for k in ("x", "y", "z")]
                         for row in rows if row["kind"] == "wall" and row["reverse"] == "0"])
    if bounds.shape != (2, 3):
        raise ValueError("Missing actual occupied voxel bounds")
    lo, hi = bounds
    wall = np.asarray([[lo[0], lo[1], lo[2]], [hi[0], lo[1], lo[2]],
                       [hi[0], hi[1], lo[2]], [lo[0], hi[1], lo[2]],
                       [lo[0], lo[1], hi[2]], [hi[0], lo[1], hi[2]],
                       [hi[0], hi[1], hi[2]], [lo[0], hi[1], hi[2]]])
    faces = ([0, 1, 2, 3], [4, 5, 6, 7], [0, 1, 5, 4],
             [1, 2, 6, 5], [2, 3, 7, 6], [3, 0, 4, 7])
    view.add_collection3d(Poly3DCollection([wall[list(face)] for face in faces],
                                          facecolor="#86929b", edgecolor="#596674", alpha=.24))
    for direction in (0, 1):
        for agent in (0, 1):
            selected = [row for row in rows if row["kind"] == "physical"
                        and int(row["reverse"]) == direction and int(row["agent"]) == agent]
            if len(selected) < 2:
                raise ValueError("Both directions and both agents must have physical evidence")
            points = np.asarray([[float(row[k]) for k in ("x", "y", "z")] for row in selected])
            times = np.asarray([float(row["seconds"]) for row in selected])
            if np.any(np.diff(times) <= 0):
                raise ValueError("Nonmonotonic physical timestamps")
            speeds = np.linalg.norm(np.diff(points, axis=0), axis=1) / np.diff(times)
            speed.plot(times[1:], speeds, color=colors[agent],
                       ls="-" if direction == 0 else "--", alpha=1 if direction == 0 else .6)
            if direction == 0:
                view.plot(*points.T, color=colors[agent], lw=2.4)
                view.scatter(*points[0], color=colors[agent], s=35)
                view.scatter(*points[-1], color=colors[agent], marker="*", s=90)
    old = np.asarray([[float(row[k]) for k in ("x", "y", "z")]
                      for row in rows if row["kind"] == "old" and row["reverse"] == "0"])
    view.plot(*old.T, color="#8a939b", ls=":", lw=2)
    view.set(xlabel="X (m)", ylabel="Y (m)", zlabel="Z (m)",
             xlim=(-9, 9), ylim=(-9, 9), zlim=(-4, 4), title="Mur ajouté · route recalculée")
    view.set_box_aspect((18, 18, 8))
    view.view_init(elev=26, azim=-50)
    speed.set(xlabel="Temps simulé (s)", ylabel="Vitesse observée (m/s)",
              title="Mouvement exécuté · deux directions", ylim=(0, None))
    speed.grid(alpha=.2)
    fig.text(.07, .94, "Replanification après modification du terrain", fontsize=22,
             color="#203246", weight="bold")
    measurements = re.findall(r"edited_volume reverse=[01] steps=\d+ agents=2 replan_ms=([\d.]+)",
                              log.read_text(encoding="utf-8"))
    if len(measurements) != 2:
        raise ValueError("Missing completed forward/reverse native measurements")
    timings = " / ".join(f"{float(value):.2f}" for value in measurements)
    fig.text(.07, .89, f"4 arrivées · replan aller / retour : {timings} ms · {environment}", fontsize=12)
    fig.legend(handles=[
        Line2D([], [], color=colors[0], lw=2, label="Bleu : agent 1"),
        Line2D([], [], color=colors[1], lw=2, label="Orange : agent 2"),
        Line2D([], [], color="#8a939b", ls=":", label="Pointillé : ancienne route"),
        Line2D([], [], color="#203246", ls="--", label="Tirets : retour"),
        Line2D([], [], color="#203246", marker="o", ls="", label="Rond : départ"),
        Line2D([], [], color="#203246", marker="*", ls="", label="Étoile : arrivée"),
    ], loc="lower center", ncol=3, frameon=False, bbox_to_anchor=(.5, .05))
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=150)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--log", type=Path, required=True, help="Completed native replay log")
    parser.add_argument("--environment", required=True, help="Actual platform and build configuration")
    args = parser.parse_args()
    render(args.source, args.output, args.log, args.environment)
