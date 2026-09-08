"""Render JSON exported by the Ground tests, without inventing physical trajectories.

Usage: python render_ground_evidence.py capture.json image.png --title "Ground test"
Requires matplotlib and numpy. The JSON remains the authoritative numerical capture.
"""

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
from matplotlib.ticker import MaxNLocator
from mpl_toolkits.mplot3d.art3d import Poly3DCollection
import numpy as np


def render(source, destination, title):
    raw = gzip.decompress(source.read_bytes()) if source.suffix == ".gz" else source.read_bytes()
    data = json.loads(raw)
    triangles = np.asarray(data["triangles"], dtype=float)
    origin = triangles.min(axis=(0, 1))
    origin[2] = 0
    triangles -= origin
    plt.rcParams.update({"font.family": "DejaVu Sans", "font.size": 10})
    fig = plt.figure(figsize=(14, 7), facecolor="#f5f7fa")
    ax = fig.add_axes((0.065, 0.22, 0.42, 0.62))
    iso = fig.add_axes((0.53, 0.15, 0.42, 0.71), projection="3d", computed_zorder=False)
    heights = triangles[:, :, 2].mean(axis=1)
    norm = plt.Normalize(heights.min(), max(heights.max(), heights.min() + 0.1))
    colors = plt.get_cmap("Greys")(0.10 + 0.30 * norm(heights))
    ax.add_collection(PolyCollection(triangles[:, :, :2], facecolors=colors,
                                     edgecolors="#b8bec7", linewidths=0.22, zorder=0))
    iso.add_collection3d(Poly3DCollection(triangles, facecolors=colors,
                                         edgecolors="#b8bec7", linewidths=0.15,
                                         alpha=0.5, zsort="min"))
    navmesh = [np.asarray(polygon) - origin for polygon in data.get("navigation_mesh", [])]
    ax.add_collection(PolyCollection([polygon[:, :2] for polygon in navmesh],
                                     facecolors="none", edgecolors="#59677a",
                                     linewidths=0.48, alpha=0.6, zorder=2))
    extent = triangles.max(axis=(0, 1))
    tile = data["tile_size"]
    for axis in (0, 1):
        positions = np.arange(np.ceil(origin[axis] / tile) * tile,
                              origin[axis] + extent[axis] + 0.001, tile) - origin[axis]
        for value in positions:
            (ax.axvline if axis == 0 else ax.axhline)(value, color="#94a3b8", lw=0.7,
                                                     ls=(0, (3, 4)), zorder=1)
    for name, color, width in (("reference", "#bd6d16", 3.6), ("streamed", "#007c91", 2.0)):
        path = data[name]
        corridor = path.get("corridor", [])
        boundaries = [np.asarray(cell["vertices"]) - origin for cell in corridor]
        detail = [np.asarray(triangle) - origin for cell in corridor for triangle in cell["triangles"]]
        ax.add_collection(PolyCollection([triangle[:, :2] for triangle in detail],
                                         facecolors=color, edgecolors=color,
                                         linewidths=0.3, alpha=0.18, zorder=3))
        ax.add_collection(PolyCollection([polygon[:, :2] for polygon in boundaries],
                                         facecolors="none", edgecolors=color,
                                         linewidths=1.0, alpha=0.8, zorder=3))
        iso.add_collection3d(Poly3DCollection(detail, facecolors=color, edgecolors=color,
                                             linewidths=0.25, alpha=0.22))
        points = np.asarray(path["points"], dtype=float) - origin
        actions = {(a["entry"], a["exit"]) for a in path["actions"]}
        # Plot each continuous edge separately; action endpoints are joined by a dotted chord.
        # This chord denotes an explicit discontinuity, never a simulated jump parabola.
        for i in range(len(points) - 1):
            action = any(start <= i < end for start, end in actions)
            pair = points[i:i + 2]
            kwargs = {"color": "#c02669" if action else color,
                      "lw": width, "ls": ":" if action else "-"}
            ax.plot(pair[:, 0], pair[:, 1], **kwargs, zorder=4)
            iso.plot(pair[:, 0], pair[:, 1], pair[:, 2], **kwargs, zorder=5)
        if name == "streamed":
            for index, marker, label in ((0, "o", "Départ"), (-1, "*", "Arrivée")):
                p = points[index]
                ax.scatter(p[0], p[1], s=85, marker=marker, c=color,
                           edgecolors="white", zorder=6)
                ax.annotate(label, p[:2], xytext=(6, 9), textcoords="offset points", color=color)
            for action in path["actions"]:
                pair = points[[action["entry"], action["exit"]]]
                ax.scatter(pair[:, 0], pair[:, 1], s=32, c="#c02669", zorder=7)
                iso.scatter(pair[:, 0], pair[:, 1], pair[:, 2], s=32, c="#c02669", depthshade=False)
    ax.autoscale_view()
    ax.set_aspect("equal", adjustable="box")
    ax.set_xlabel("X (m)")
    ax.set_ylabel("Y (m)")
    ax.set_title("Maillage et corridors", loc="left", pad=16)
    iso.set(xlim=(0, extent[0]), ylim=(0, extent[1]),
            zlim=(triangles[:, :, 2].min() - 0.2, max(triangles[:, :, 2].max(), 1) + 0.2),
            xlabel="X (m)", ylabel="Y (m)", zlabel="Z (m)")
    zmin, zmax = iso.get_zlim()
    ticks = MaxNLocator(nbins=3).tick_values(zmin, zmax)
    iso.set_zticks([tick for tick in ticks if zmin <= tick <= zmax])
    iso.tick_params(axis="z", labelsize=9, pad=2)
    iso.set_zlabel("Z (m)", labelpad=8)
    iso.set_box_aspect((extent[0], extent[1], max(zmax - zmin, extent[0] * 0.25)))
    iso.view_init(elev=27, azim=-65)
    iso.set_title("Vue 3D", pad=8)
    fig.text(0.06, 0.94, title, fontsize=21, weight="bold", color="#18283b")
    handles = [Line2D([0], [0], color=color, lw=3, ls=style, label=label)
               for color, style, label in (("#bd6d16", "-", "Monolithique : chemin calculé en un bloc"),
                                            ("#007c91", "-", "Streaming : chemin calculé par tuiles"),
                                            ("#c02669", ":", "Saut / chute : liaison entre deux appuis"))]
    handles.extend([Line2D([0], [0], color="#59677a", lw=0.7, label="Navmesh : surfaces navigables"),
                    Line2D([0], [0], color="#94a3b8", ls="--", label="Tuiles : découpage du terrain"),
                    Patch(facecolor="#007c91", alpha=0.25, label="Corridors colorés : zones retenues pour le trajet")])
    fig.legend(handles=handles, loc="lower left", bbox_to_anchor=(0.055, 0.025), ncol=3, frameon=False)
    destination.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(destination, dpi=160, facecolor=fig.get_facecolor())
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path)
    parser.add_argument("image", type=Path)
    parser.add_argument("--title", default="Ground · preuve visuelle du test")
    args = parser.parse_args()
    render(args.capture, args.image, args.title)
