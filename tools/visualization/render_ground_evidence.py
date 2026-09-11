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
from mpl_toolkits.mplot3d import proj3d
from mpl_toolkits.mplot3d.art3d import Poly3DCollection
import numpy as np


def render(source, destination, title, context="Debug · WSL ARM64"):
    raw = gzip.decompress(source.read_bytes()) if source.suffix == ".gz" else source.read_bytes()
    data = json.loads(raw)
    triangles = np.asarray(data["triangles"], dtype=float)
    origin = triangles.min(axis=(0, 1))
    origin[2] = 0
    triangles -= origin
    plt.rcParams.update({"font.family": "DejaVu Sans", "font.size": 10})
    fig = plt.figure(figsize=(16, 11), facecolor="#f5f7fa")
    ax = fig.add_axes((0.06, 0.34, 0.40, 0.53))
    iso = fig.add_axes((0.49, 0.32, 0.47, 0.57), projection="3d", computed_zorder=False)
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
        if detail:
            iso.add_collection3d(Poly3DCollection(detail, facecolors=color, edgecolors=color,
                                                 linewidths=0.25, alpha=0.22))
        points = np.asarray(path["points"], dtype=float).reshape(-1, 3) - origin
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
        if name == "streamed" and len(points):
            for index, marker, label in ((0, "o", "Départ"), (-1, "*", "Arrivée")):
                p = points[index]
                ax.scatter(p[0], p[1], s=85, marker=marker, c=color,
                           edgecolors="white", zorder=6)
                ax.annotate(label, p[:2], xytext=(6, 9), textcoords="offset points", color=color)
                iso.scatter(p[0], p[1], p[2], s=85, marker=marker, c=color,
                            edgecolors="white", depthshade=False, zorder=7)
            for action in path["actions"]:
                pair = points[[action["entry"], action["exit"]]]
                ax.scatter(pair[:, 0], pair[:, 1], s=32, c="#c02669", zorder=7)
                iso.scatter(pair[:, 0], pair[:, 1], pair[:, 2], s=32, c="#c02669", depthshade=False)
    requested = np.asarray(data.get("requested_endpoints", []), dtype=float).reshape(-1, 3) - origin
    for point, marker in zip(requested, ("o", "*")):
        ax.scatter(*point[:2], s=110, marker=marker, c="#793bb3", edgecolors="white", zorder=8)
        iso.scatter(*point, s=110, marker=marker, c="#793bb3", edgecolors="white",
                    depthshade=False, zorder=8)
    ax.autoscale_view()
    ax.set_aspect("equal", adjustable="box")
    ax.set_xlabel("X (m)")
    ax.set_ylabel("Y (m)")
    ax.set_title("Maillage et corridors", loc="left", pad=16)
    # Include quantized surface/path heights as well as source geometry. Padding and
    # box dimensions use the same world units; no scene-dependent relief normalization.
    xyz = np.concatenate([triangles.reshape(-1, 3), requested] + navmesh + [
        np.asarray(data[name]["points"]).reshape(-1, 3) - origin for name in ("reference", "streamed")])
    low, high = xyz.min(axis=0), xyz.max(axis=0)
    span = high - low
    padding = np.maximum(span * 0.04, max(span.max(), 1e-6) * 0.002)
    low, high = low - padding, high + padding
    vertical_scale = 4
    iso.set(xlim=(low[0], high[0]), ylim=(low[1], high[1]), zlim=(low[2], high[2]),
            xlabel="X (m)", ylabel="Y (m)", zlabel="Z (m)")
    iso.tick_params(axis="z", labelsize=9, pad=2)
    iso.set_zlabel("Z (m)", labelpad=8)
    iso.set_box_aspect((high - low) * np.array([1, 1, vertical_scale]))
    iso.set_proj_type("ortho")
    iso.view_init(elev=32, azim=-65)
    # Thin flat scenes have very little projected Z space. Retain only ticks whose
    # labels fit on screen, rather than stretching their physical vertical scale.
    fig.canvas.draw()
    ticks = MaxNLocator(nbins=3).tick_values(low[2], high[2])
    visible_ticks, previous = [], None
    for tick in ticks:
        if not low[2] <= tick <= high[2]:
            continue
        projected = proj3d.proj_transform(high[0], high[1], tick, iso.get_proj())
        pixel = iso.transData.transform(projected[:2])
        if previous is None or np.linalg.norm(pixel - previous) >= 18 * fig.dpi / 72:
            visible_ticks.append(tick)
            previous = pixel
    iso.set_zticks(visible_ticks)
    iso.set_title("Vue 3D · relief ×4, axes en mètres", pad=8)
    fig.text(0.06, 0.94, title, fontsize=23, weight="bold", color="#18283b")
    handles = [Line2D([0], [0], color=color, lw=3, ls=style, label=label)
               for color, style, label in (
                   ("#bd6d16", "-", "Monolithique : trajet orange\ncalculé sur tout le terrain à la fois"),
                   ("#007c91", "-", "Streaming : trajet bleu\ncalculé à travers les tuiles assemblées"),
                   ("#c02669", ":", "Saut / chute : passage dans le vide\nle pointillé relie le départ à l'atterrissage"))]
    handles.extend([
        Line2D([0], [0], color="#59677a", lw=0.7,
               label="Navmesh : polygones gris\nsurfaces où l'agent peut marcher"),
        Line2D([0], [0], color="#94a3b8", ls="--",
               label="Tuiles : limites en tirets\nzones construites séparément"),
        Patch(facecolor="#007c91", alpha=0.25,
              label="Corridors : surfaces colorées\npolygones retenus pour chaque trajet"),
        Line2D([0], [0], color="#b8bec7", lw=0.7,
               label="Maillage fin : triangles gris clairs\nrelief du terrain d'origine"),
        Line2D([0], [0], color="#007c91", marker="o", ls="none",
               label="Repères : cercle = départ\nétoile = arrivée")])
    if len(requested):
        handles.append(Line2D([0], [0], color="#793bb3", marker="*", ls="none",
                              label="Demande : positions visées\ncercle = départ, étoile = destination"))
    fig.legend(handles=handles, loc="lower left", bbox_to_anchor=(0.055, 0.025),
               ncol=3, frameon=False, fontsize=10, labelspacing=1.1, columnspacing=2.8)
    timings = data["timings_ms"]
    fig.text(0.06, 0.285, f"Calcul natif · {len(triangles):,} triangles source".replace(",", " "),
             fontsize=13, weight="bold", color="#18283b")
    for name, column, color, label in (("reference", 0.06, "#bd6d16", "Monolithique"),
                                      ("streamed", 0.51, "#007c91", "Streaming")):
        key = "reference" if name == "reference" else "stream"
        path = data[name]
        fig.text(column, 0.25,
                 f"{label}   Construction : {timings[key + '_build']:.2f} ms"
                 f"   ·   Recherche : {timings[key + '_query']:.2f} ms",
                 color=color, fontsize=11, weight="bold")
        fig.text(column, 0.223,
                 f"Trajet : {path['length']:.2f} m   ·   {len(path['points'])} points"
                 f"   ·   {len(path['corridor'])} polygones   ·   {len(path['actions'])} saut(s) / chute(s)",
                 fontsize=10, color="#34445a")
    fig.text(0.06, 0.184,
             context,
             fontsize=9, color="#52637a")
    destination.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(destination, dpi=160, facecolor=fig.get_facecolor())
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path)
    parser.add_argument("image", type=Path)
    parser.add_argument("--title", default="Ground · preuve visuelle du test")
    parser.add_argument("--context", default="Debug · WSL ARM64")
    args = parser.parse_args()
    render(args.capture, args.image, args.title, args.context)
