"""Render asserted native Engine obstacle captures; no inferred routes or corridors."""
import argparse
import gzip
import json
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.collections import PolyCollection
from matplotlib.lines import Line2D
from matplotlib.patches import Patch, Rectangle
from matplotlib.ticker import MaxNLocator
from mpl_toolkits.mplot3d.art3d import Poly3DCollection
import numpy as np

BG = "#f4f7fb"
INK = "#203246"
TEAL = "#00879a"
RED = "#c65355"
GOLD = "#df9b36"
PHASES = ["Terrain initial", "Obstacle intégré", "Source resynchronisée",
          "Budget refusé", "Obstacle déplacé", "Obstacle retiré"]


def read(path):
    if not path.exists():
        path = Path(str(path) + ".gz")
    raw = path.read_bytes()
    return json.loads(gzip.decompress(raw) if path.suffix == ".gz" else raw)


def load(directory, name):
    manifest = read(directory / f"{name}.json")
    for frame in manifest["frames"]:
        frame["data"] = read(directory / frame["file"])
        path = frame["data"]["streamed"]
        if bool(path["points"]) != frame["clear"]:
            raise ValueError("stale or missing native route")
        if frame["clear"] and not path["corridor"]:
            raise ValueError("missing retained corridor")
        if not frame["data"]["navigation_mesh"]:
            raise ValueError("missing published mesh")
    return manifest


def legend(fig, environment, vertical=False):
    handles = [
        Line2D([], [], color="#c6d2df", lw=1, label="Grille · repères de 1 m"),
        Line2D([], [], color="#60738b", ls="--", label="Région · limite de navigation"),
        Patch(facecolor="#dde5ee", edgecolor="#76899f", label="Maillage · polygones navigables"),
        Patch(facecolor=TEAL, alpha=.3, label="Corridor · cellules retenues"),
        Line2D([], [], color=TEAL, lw=3, label="Trajet · chemin natif"),
        Patch(facecolor=RED, alpha=.4, label="Obstacle · boîte observée"),
        Patch(facecolor=GOLD, alpha=.3, label="Marge · géométrie ajoutée"),
        Line2D([], [], color=TEAL, marker="*", label="● Départ    ★ Arrivée"),
    ]
    fig.legend(handles=handles, loc="lower left", bbox_to_anchor=(.035, .035),
               frameon=False, ncol=4, fontsize=10, columnspacing=2.1, labelspacing=1.0)
    fig.text(.04, .015, environment + ("   ·   Z ×4" if vertical else ""),
             fontsize=9, color="#61728a")


def metrics(frame):
    data = frame["data"]
    path = data["streamed"]
    times = data["timings_ms"]
    length = f'{path["length"]:.1f} m' if frame["clear"] else "—"
    return (f'Opération {times["stream_build"]:.2f} ms   ·   Requête {times["stream_query"]:.2f} ms\n'
            f'Maillage {len(data["navigation_mesh"])} poly.   ·   Corridor {len(path["corridor"])} cell.   ·   Route {length}\n'
            f'Révision {frame["revision"]}   ·   {frame["tiles"]} tuile(s)')


def plan(ax, frame, padding, margin):
    data = frame["data"]
    triangles = np.asarray(data["triangles"])
    ax.set_facecolor("white")
    ax.add_collection(PolyCollection(triangles[:, :, :2], facecolor="#f0f3f7",
                                     edgecolor="#c0cbd7", lw=.55, zorder=1))
    lo, hi = triangles.min(axis=(0, 1)), triangles.max(axis=(0, 1))
    for x in np.arange(lo[0], hi[0] + .01, 1):
        ax.plot([x, x], [lo[1], hi[1]], color="#d8e1ea", lw=.35, zorder=2)
    for y in np.arange(lo[1], hi[1] + .01, 1):
        ax.plot([lo[0], hi[0]], [y, y], color="#d8e1ea", lw=.35, zorder=2)
    mesh = [np.asarray(p) for p in data["navigation_mesh"]]
    ax.add_collection(PolyCollection([p[:, :2] for p in mesh], facecolor="#dce5ef",
                                     edgecolor="#60748b", lw=.8, alpha=.7, zorder=3))
    cells = [np.asarray(c["vertices"])[:, :2] for c in data["streamed"]["corridor"]]
    ax.add_collection(PolyCollection(cells, facecolor=TEAL, edgecolor=TEAL,
                                     alpha=.25, lw=1.1, zorder=4))
    if frame["obstacle"]:
        raw = np.asarray(frame["raw"])
        for extra, color, alpha in [(padding, GOLD, .25), (0, RED, .45)]:
            low, high = raw[0, :2] - extra, raw[1, :2] + extra
            ax.add_patch(Rectangle(low, *(high - low), facecolor=color,
                                    edgecolor=color, lw=1.4, alpha=alpha, zorder=5))
    ax.add_patch(Rectangle((0, 0), 32, 32, fill=False, edgecolor="#536a86",
                            ls=(0, (4, 3)), lw=1.2, zorder=6))
    points = np.asarray(data["streamed"]["points"])
    if len(points):
        ax.plot(points[:, 0], points[:, 1], color=TEAL, lw=2.8, zorder=7)
    for point, marker in [(frame["start"], "o"), (frame["goal"], "*")]:
        ax.scatter(*point[:2], marker=marker, s=65, color=TEAL, edgecolor="white", zorder=8)
    ax.set_xlim(-2, 61)
    ax.set_ylim((26, 40) if margin else (-6, 39))
    ax.set_aspect("equal")
    ax.set_xlabel("X (m)", labelpad=3)
    ax.set_ylabel("Y (m)", labelpad=3)
    ax.xaxis.set_major_locator(MaxNLocator(6, integer=True))
    ax.yaxis.set_major_locator(MaxNLocator(4, integer=True))
    ax.tick_params(labelsize=9)
    for spine in ax.spines.values():
        spine.set_color("#c7d3df")


def sheet(manifest, destination, environment):
    margin = manifest["scenario"] == "margin"
    fig = plt.figure(figsize=(19, 8 if margin else 12), facecolor=BG)
    fig.text(.04, .952, "Une marge extérieure qui bloque le passage" if margin
             else "Un obstacle conservé à chaque mise à jour", fontsize=25, weight="bold", color=INK)
    for i, frame in enumerate(manifest["frames"]):
        col, row = i % 3, i // 3
        x, y = .05 + .32 * col, .57 - .42 * row
        if margin:
            title_y, status_y = .85 - .39 * row, .817 - .39 * row
            plot_y, plot_h, metrics_y = .655 - .39 * row, .145, .60 - .39 * row
        else:
            title_y, status_y = y + .335, y + .308
            plot_y, plot_h, metrics_y = y + .06, .225, y - .005
        ax = fig.add_axes((x, plot_y, .275, plot_h))
        plan(ax, frame, manifest["padding"], margin)
        fig.text(x, title_y, f"{i + 1:02d}  {PHASES[i]}", fontsize=15, weight="bold", color=INK)
        fig.text(x, status_y, "PASSAGE LIBRE" if frame["clear"] else "BLOQUÉ",
                 fontsize=10, weight="bold", color=TEAL if frame["clear"] else RED)
        fig.text(x, metrics_y, metrics(frame), fontsize=9.5, color="#52677e", linespacing=1.6, va="top")
    legend(fig, environment)
    fig.savefig(destination, dpi=160, facecolor=BG)
    plt.close(fig)


def cube(low, high):
    points = np.array([[x, y, z] for x in (low[0], high[0])
                       for y in (low[1], high[1]) for z in (low[2], high[2])])
    return [points[index] for index in ([0, 1, 3, 2], [4, 6, 7, 5], [0, 4, 5, 1],
                                       [2, 3, 7, 6], [0, 2, 6, 4], [1, 5, 7, 3])]


def comparison(wall, margin, destination, environment):
    fig = plt.figure(figsize=(19, 11), facecolor=BG)
    fig.text(.04, .945, "Maillage, obstacles et corridors en 3D", fontsize=25, weight="bold", color=INK)
    cases = [(wall, 1, "Mur intégré"), (margin, 1, "Marge à la frontière"),
             (margin, 5, "Passage rouvert après retrait")]
    # Shared world bounds, including padded boxes and quantized mesh heights. A uniformly
    # scaled capture keeps the same proportions: only the fixed Z multiplier changes display.
    cloud = []
    for manifest, phase, _ in cases:
        frame = manifest["frames"][phase]
        cloud.extend(np.asarray(frame["data"]["triangles"]).reshape(-1, 3))
        for polygon in frame["data"]["navigation_mesh"]:
            cloud.extend(polygon)
        cloud.extend(frame["data"]["streamed"]["points"])
        if frame["obstacle"]:
            raw = np.asarray(frame["raw"])
            cloud.extend([raw[0] - manifest["padding"], raw[1] + manifest["padding"]])
    cloud = np.asarray(cloud)
    low, high = cloud.min(axis=0), cloud.max(axis=0)
    border = .035 * max(high - low)
    low, high = low - border, high + border
    for index, (manifest, phase, title) in enumerate(cases):
        frame = manifest["frames"][phase]
        data = frame["data"]
        ax = fig.add_axes((.015 + index * .33, .28, .33, .55), projection="3d", computed_zorder=False)
        ax.set_facecolor(BG)
        ax.set_proj_type("ortho")
        ax.view_init(elev=27, azim=-63)
        ax.add_collection3d(Poly3DCollection(np.asarray(data["triangles"]), facecolor="#e4eaf1",
                                             edgecolor="#a8b7c8", lw=.5, alpha=.6))
        source = np.asarray(data["triangles"])
        lo, hi = source.min(axis=(0, 1)), source.max(axis=(0, 1))
        for x in np.arange(lo[0], hi[0] + .01, 1):
            ax.plot([x, x], [lo[1], hi[1]], [lo[2], lo[2]], color="#c6d2df", lw=.3)
        for y in np.arange(lo[1], hi[1] + .01, 1):
            ax.plot([lo[0], hi[0]], [y, y], [lo[2], lo[2]], color="#c6d2df", lw=.3)
        ax.add_collection3d(Poly3DCollection(data["navigation_mesh"], facecolor="#b8c9d8",
                                             edgecolor="#60748b", lw=.7, alpha=.45))
        if frame["obstacle"]:
            raw = np.asarray(frame["raw"])
            for extra, color, alpha in [(manifest["padding"], GOLD, .09), (0, RED, .14)]:
                ax.add_collection3d(Poly3DCollection(cube(raw[0] - extra, raw[1] + extra),
                                                     facecolor=color, edgecolor=color, lw=.8, alpha=alpha))
        details = [triangle for cell in data["streamed"]["corridor"] for triangle in cell["triangles"]]
        if details:
            ax.add_collection3d(Poly3DCollection(details, facecolor=TEAL, edgecolor=TEAL, lw=.5, alpha=.35))
        points = np.asarray(data["streamed"]["points"])
        if len(points):
            ax.plot(points[:, 0], points[:, 1], points[:, 2], color=TEAL, lw=3, zorder=8)
        for point, marker in [(frame["start"], "o"), (frame["goal"], "*")]:
            ax.scatter(*point, marker=marker, s=45, color=TEAL, depthshade=False)
        ax.plot([0, 32, 32, 0, 0], [0, 0, 32, 32, 0], [0] * 5, color="#536a86", ls="--", lw=1)
        ax.set_xlim(low[0], high[0])
        ax.set_ylim(low[1], high[1])
        ax.set_zlim(low[2], high[2])
        ax.set_box_aspect((high - low) * [1, 1, 4])
        ax.set_xlabel("X (m)")
        ax.set_ylabel("Y (m)")
        ax.set_zlabel("Z (m)")
        ax.zaxis.set_major_locator(MaxNLocator(4))
        ax.xaxis.set_major_locator(MaxNLocator(5))
        ax.yaxis.set_major_locator(MaxNLocator(5))
        ax.tick_params(labelsize=8)
        fig.text(.05 + index * .33, .86, title, fontsize=15, weight="bold", color=INK)
        fig.text(.05 + index * .33, .215, metrics(frame), fontsize=10, color="#52677e", linespacing=1.5, va="top")
    legend(fig, environment, vertical=True)
    fig.savefig(destination, dpi=160, facecolor=BG)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("directory", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    metadata = args.directory / "environment.json"
    environment = read(metadata)["label"] if metadata.exists() else "Environnement non renseigné"
    plt.rcParams.update({"font.family": "DejaVu Sans", "font.size": 10, "text.color": INK})
    wall, margin = load(args.directory, "wall"), load(args.directory, "margin")
    sheet(wall, args.output / "obstacle-cycle.png", environment)
    sheet(margin, args.output / "obstacle-margin.png", environment)
    comparison(wall, margin, args.output / "obstacle-3d.png", environment)
