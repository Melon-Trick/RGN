"""Render explicit Ground contract captures; center links are not physical trajectories."""
import argparse
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.collections import PolyCollection
from matplotlib.lines import Line2D
from mpl_toolkits.mplot3d.art3d import Poly3DCollection
import numpy as np


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path)
    parser.add_argument("--maximum-bytes", type=int, required=True)
    parser.add_argument("--context", required=True, help="Actual corpus/build/OS used in the capture")
    args = parser.parse_args()
    if args.maximum_bytes <= 0 or args.source.stat().st_size > args.maximum_bytes:
        parser.error("Capture exceeds the explicitly selected byte limit")
    polygons, route = [], []
    for line in args.source.read_text(encoding="utf-8").splitlines():
        tag, *values = line.split()
        points = np.asarray([float(value) for value in values]).reshape(-1, 3)
        if not np.isfinite(points).all():
            parser.error("Non-finite capture coordinates")
        if tag == "polygon" and len(points) >= 3:
            polygons.append(points)
        elif tag == "route" and len(points) == 1:
            route.append(points[0])
        else:
            parser.error("Invalid native topology record")
    if not polygons or not route:
        parser.error("Capture needs both topology and a graph route")
    route = np.asarray(route)
    vertices = np.concatenate(polygons)
    cost = np.linalg.norm(np.diff(route, axis=0), axis=1).sum()
    plt.rcParams.update({"font.family": "DejaVu Sans", "font.size": 10})
    figure = plt.figure(figsize=(14, 8), facecolor="#f5f7fa")
    top = figure.add_subplot(121)
    view = figure.add_subplot(122, projection="3d")
    top.add_collection(PolyCollection([p[:, [0, 2]] for p in polygons],
        facecolors="#cbd5e1", edgecolors="#64748b", linewidths=.5))
    top.plot(route[:, 0], route[:, 2], "o-", color="#d97706", markersize=4, linewidth=2)
    top.scatter(route[[0, -1], 0], route[[0, -1], 2], c=["#15803d", "#b91c1c"], zorder=5)
    top.autoscale_view()
    top.set_aspect("equal", adjustable="box")
    top.set(xlabel="Local X", ylabel="Local Z", title="Topology · top view")
    view.add_collection3d(Poly3DCollection([p[:, [0, 2, 1]] for p in polygons],
        facecolors="#cbd5e1", edgecolors="#64748b", linewidths=.25, alpha=.5))
    view.plot(route[:, 0], route[:, 2], route[:, 1], "o-", color="#d97706", linewidth=2, markersize=3)
    low, high = vertices.min(axis=0), vertices.max(axis=0)
    center, radius = (low + high) / 2, (high - low).max() / 2
    if radius == 0:
        parser.error("Degenerate topology envelope")
    for setter, axis in [(view.set_xlim, 0), (view.set_ylim, 2), (view.set_zlim, 1)]:
        setter(center[axis] - radius, center[axis] + radius)
    view.set_box_aspect((1, 1, 1))
    view.set(xlabel="Local X", ylabel="Local Z", zlabel="Local Y", title="Topology · Y up")
    figure.suptitle("Ground candidate and shared A*", fontsize=17, fontweight="bold", y=.96)
    figure.text(.5, .90, args.context, ha="center")
    figure.text(.5, .14, f"{len(polygons)} polygons · {len(route)} states · graph cost {cost:.5f}", ha="center")
    figure.legend(handles=[Line2D([], [], color="#64748b", label="Mesh"),
        Line2D([], [], color="#d97706", marker="o", label="Graph route"),
        Line2D([], [], color="#15803d", marker="o", linestyle="none", label="Start"),
        Line2D([], [], color="#b91c1c", marker="o", linestyle="none", label="Goal")],
        loc="lower center", bbox_to_anchor=(.5, .07), ncol=4, frameon=False)
    figure.text(.5, .035, "Segments connect polygon centers; physical movement is not validated.", ha="center", color="#475569")
    figure.subplots_adjust(top=.85, bottom=.23, left=.07, right=.98, wspace=.18)
    figure.savefig(args.destination, dpi=120, facecolor=figure.get_facecolor())
    plt.close(figure)


if __name__ == "__main__":
    main()
