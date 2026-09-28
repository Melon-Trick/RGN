#!/usr/bin/env python3
"""Render the native incremental corpus CSV; no route computation in the renderer."""
from __future__ import annotations

import argparse
import csv
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D
from matplotlib.ticker import MaxNLocator
import numpy as np


def render(source: Path, output: Path) -> None:
    with source.open(encoding="utf-8", newline="") as stream:
        reader = csv.DictReader(stream)
        fields = reader.fieldnames
        if not fields or not {"node", "next"}.issubset(fields):
            raise ValueError("native field must declare node and next identifiers")
        # Stable geometry IDs use all 64 bits; float64 would silently merge distinct nodes.
        dtype = [(name, np.uint64 if name in {"node", "next"} else np.float64)
                 for name in fields]
        data = np.array([tuple(row[name] for name in fields) for row in reader], dtype=dtype)
    live = data[data["reachable"] == 1]
    if not len(live):
        raise ValueError("native field has no reachable nodes")
    by_id = {int(row["node"]): row for row in live}
    cursor = int(live[np.argmax(live["cost"])]["node"])
    route = []
    seen = set()
    while cursor:
        if cursor in seen or cursor not in by_id:
            raise ValueError("cyclic or incomplete native field")
        seen.add(cursor)
        row = by_id[cursor]
        route.append([row[axis] for axis in ("x", "y", "z")])
        cursor = int(row["next"])
    route = np.asarray(route)
    fig = plt.figure(figsize=(14, 8), facecolor="#f4f7fa")
    top = fig.add_subplot(121)
    view = fig.add_subplot(122, projection="3d")
    top.scatter(data["x"], data["y"], s=3, color="#c5ccd4", alpha=.4, rasterized=True)
    colors = top.scatter(live["x"], live["y"], c=live["cost"], cmap="viridis", s=7, rasterized=True)
    subset = live[::max(1, len(live) // 250)]
    top.quiver(subset["x"], subset["y"], subset["dx"], subset["dy"], color="#222b39", alpha=.65)
    top.plot(route[:, 0], route[:, 1], color="#ed852b", linewidth=2)
    top.set(xlabel="X (m)", ylabel="Y (m)", title="Coûts et directions vers la même destination")
    top.set_aspect("equal", adjustable="box")
    view.scatter(data["x"], data["y"], data["z"], s=2, color="#c5ccd4", alpha=.15, rasterized=True)
    view.scatter(live["x"], live["y"], live["z"], c=live["cost"], cmap="viridis", s=5, rasterized=True)
    view.plot(*route.T, color="#ed852b", linewidth=2)
    spans = np.asarray([np.ptp(data[axis]) for axis in ("x", "y", "z")])
    view.set_box_aspect(np.maximum(spans, np.max(spans) * .01))
    view.set(xlabel="X (m)", ylabel="Y (m)", zlabel="Z (m)", title="Graphe de triangles • proportions réelles")
    view.view_init(elev=45, azim=-65)
    view.zaxis.set_major_locator(MaxNLocator(2))
    fig.suptitle(f"Flow field natif · {source.stem.removeprefix('incremental-')}", fontsize=20, weight="bold")
    fig.text(.07, .91, f"{len(data):,} cellules · {len(live):,} accessibles · {len(route)-1} passages sur le trajet illustré".replace(",", " "), fontsize=11)
    fig.legend(handles=[
        Line2D([], [], color="#ed852b", lw=3, label="Orange : cellules successives du graphe"),
        Line2D([], [], marker=">", color="#222b39", lw=0, label="Flèches : direction vers le prochain passage"),
        Line2D([], [], marker="o", color="#c5ccd4", lw=0, label="Gris : cellules sans accès à cet objectif"),
    ], loc="lower center", ncol=1, frameon=False)
    fig.subplots_adjust(left=.065, right=.95, bottom=.28, top=.84, wspace=.15)
    scale = fig.add_axes((.35, .19, .3, .018))
    fig.colorbar(colors, cax=scale, orientation="horizontal", label="Coût restant vers la destination")
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=150, facecolor=fig.get_facecolor())
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    render(args.source, args.output)
