"""Render native congestion corpus captures and their checked before/after summary."""

import argparse
import gzip
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.collections import PolyCollection
from matplotlib.lines import Line2D
from matplotlib.patches import Patch
from mpl_toolkits.mplot3d.art3d import Poly3DCollection
import numpy as np


def render(summary, capture, output, case_file, case_id):
    comparison = json.loads(summary.read_text(encoding="utf-8"))
    row = next(row for row in comparison["cases"] if row["file"] == case_file and row["case"] == case_id)
    raw = gzip.decompress(capture.read_bytes()) if capture.suffix == ".gz" else capture.read_bytes()
    data = json.loads(raw)
    terrain = np.asarray(data["triangles"], dtype=float)
    origin = terrain.min(axis=(0, 1)) * np.array([1, 1, 0])
    terrain -= origin
    fig = plt.figure(figsize=(15, 10), facecolor="#f5f7fa")
    top = fig.add_axes((.055, .22, .41, .64))
    perspective = fig.add_axes((.50, .20, .47, .68), projection="3d", computed_zorder=False)
    top.add_collection(PolyCollection(terrain[:, :, :2], facecolors="#e1e6ea", edgecolors="#adb8c1", linewidths=.25))
    perspective.add_collection3d(Poly3DCollection(terrain, facecolors="#cbd4da", edgecolors="#8c9aa5", linewidths=.2, alpha=.45))
    colors = ("#b97019", "#008698")
    for name, color, width in zip(("reference", "streamed"), colors, (4, 2)):
        path = data[name]
        points = np.asarray(path["points"]) - origin
        for index in range(len(points) - 1):
            action = any(a["entry"] <= index < a["exit"] for a in path["actions"])
            style = {"color": "#b73277" if action else color, "lw": width, "ls": ":" if action else "-"}
            edge = points[index:index + 2]
            top.plot(*edge[:, :2].T, **style)
            perspective.plot(*edge.T, **style, zorder=5)
        corridor = [np.asarray(cell["vertices"]) - origin for cell in path["corridor"]]
        top.add_collection(PolyCollection([cell[:, :2] for cell in corridor], facecolors=color, edgecolors=color, linewidths=.35, alpha=.15))
        for axis in (top, perspective):
            for index, marker in ((0, "o"), (-1, "*")):
                coordinates = points[index] if axis is perspective else points[index, :2]
                axis.scatter(*coordinates, marker=marker, s=85, color=color, edgecolors="white", zorder=6)
    top.autoscale_view()
    top.set(aspect="equal", xlabel="X local (m)", ylabel="Y local (m)", title="Trajets et corridors")
    low, high = terrain.min(axis=(0, 1)), terrain.max(axis=(0, 1))
    padding = np.maximum((high - low) * .04, .1)
    low, high = low - padding, high + padding
    perspective.set(xlim=(low[0], high[0]), ylim=(low[1], high[1]), zlim=(low[2], high[2]), xlabel="X local (m)", ylabel="Y local (m)", zlabel="Z (m)", title="Terrain 3D · relief ×4")
    perspective.set_box_aspect((high - low) * [1, 1, 4])
    perspective.set_proj_type("ortho")
    perspective.view_init(elev=32, azim=-65)
    perspective.locator_params(axis="z", nbins=3)
    fig.text(.055, .94, f"Congestion : {comparison['before_success']} → {comparison['after_success']} chemins / {comparison['total']}", fontsize=23, weight="bold", color="#18283b")
    fig.text(.055, .89, f"{comparison['recovered']} refus corrigés · quota inchangé : 1 024 expansions · mêmes parcours", fontsize=12, color="#34445a")
    fig.legend(handles=[Line2D([], [], color=colors[0], lw=3, label="Orange : trajet sans trafic"),
                        Line2D([], [], color=colors[1], lw=3, label="Bleu : trajet sous congestion"),
                        Line2D([], [], color="#81919d", marker="o", label="Cercle : départ · étoile : arrivée"),
                        Patch(facecolor=colors[1], alpha=.2, label="Surfaces colorées : corridors"),
                        Line2D([], [], color="#adb8c1", label="Triangles gris : terrain"),
                        *([Line2D([], [], color="#b73277", ls=":", label="Pointillés : lien d’action")]
                          if any(data[name]["actions"] for name in ("reference", "streamed")) else [])],
               loc="lower left", bbox_to_anchor=(.05, .095), ncol=3, frameon=False)
    fig.text(.055, .08, f"Cas {case_id} · coût natif : {row['after_cost']:.2f} · longueur : {data['streamed']['length']:.2f} m · {row['query_ms']:.1f} ms", fontsize=11)
    fig.text(.055, .045, "Release · Windows ARM64", fontsize=10, color="#52637a")
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=150)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("summary", type=Path)
    parser.add_argument("capture", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--case-file", required=True)
    parser.add_argument("--case", type=int, default=0)
    args = parser.parse_args()
    render(args.summary, args.capture, args.output, args.case_file, args.case)
