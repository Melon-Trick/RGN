"""Render source/corridor geometry exported by the native editor runner."""

from __future__ import annotations

import argparse
import colorsys
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.lines import Line2D
from mpl_toolkits.mplot3d.art3d import Line3DCollection, Poly3DCollection


def draw_regions(ax, report, minimum_box_edge=0):
    """Render owned native primitives; box corner order preserves moving reference frames."""
    triangles, triangle_colors, edges, edge_colors, points = [], [], [], [], []
    for snapshot in report.get("inspections", []):
        for primitive in snapshot["primitives"]:
            if primitive["layer"] != 4:
                continue
            vertices = np.asarray(primitive["points"])
            color = colorsys.hsv_to_rgb((primitive["region"] * .618034) % 1, .65, .8)
            if primitive["kind"] == 2:
                triangles.append(vertices)
                triangle_colors.append(color)
            elif primitive["kind"] == 3:
                if min(np.linalg.norm(vertices[axis] - vertices[0]) for axis in (1, 2, 4)) < minimum_box_edge:
                    continue
                for corner in range(8):
                    for axis in (1, 2, 4):
                        if corner & axis == 0:
                            edges.append(vertices[[corner, corner | axis]])
                            edge_colors.append(color)
            else:
                continue
            points.append(vertices)
    if triangles:
        ax.add_collection3d(Poly3DCollection(triangles, facecolors=triangle_colors, alpha=.4, linewidth=.1))
    if edges:
        ax.add_collection3d(Line3DCollection(edges, colors=edge_colors, linewidths=.3, alpha=.4))
    return points


def draw(ax, report, compact=False, view="navigation", minimum_box_edge=0):
    source = np.asarray(report["source_geometry"])
    ax.add_collection3d(
        Poly3DCollection(source, facecolor="#718496", edgecolor="none", alpha=0.22)
    )
    points = [source.reshape(-1, 3)]
    traffic_edges = []
    for observation in report.get("traffic", {}).get("observations", []):
        lo, hi = np.asarray(observation["min"]), np.asarray(observation["max"])
        corners = np.array([[hi[axis] if corner & (1 << axis) else lo[axis]
                             for axis in range(3)] for corner in range(8)])
        for corner in range(8):
            for axis in (1, 2, 4):
                if corner & axis == 0:
                    traffic_edges.append(corners[[corner, corner | axis]])
        points.append(corners)
    if traffic_edges:
        ax.add_collection3d(Line3DCollection(traffic_edges, colors="#c63b51", linewidths=1))
    if view == "regions":
        points.extend(draw_regions(ax, report, minimum_box_edge))
    for actor in report["agents"]:
        corridor = np.asarray(actor.get("corridor", []))
        if corridor.size and view == "navigation":
            volume = any(span.get("geometry") == "volume"
                         for span in actor.get("corridor_spans", []))
            ax.add_collection3d(
                Poly3DCollection(
                    corridor, facecolor="#18bca4",
                    edgecolor="#159b8b" if volume else "none",
                    linewidth=0.15 if volume else 0, alpha=0.09 if volume else 0.16
                )
            )
            points.append(corridor.reshape(-1, 3))
        for key, color, width in [("route", "#108ac2", 1), ("trail", "#ea9028", 1.8)]:
            route = np.asarray(actor[key])
            if route.size:
                ax.plot(*route.T, color=color, lw=width)
                points.append(route)
        failure = actor["first_failure"]
        if failure:
            ax.scatter(*failure["position"], color="#db3348", marker="x", s=35)
    vertices = np.concatenate(points)
    low, high = vertices.min(axis=0), vertices.max(axis=0)
    span = np.maximum(high - low, 1)
    ax.set(
        xlim=(low[0] - 1, high[0] + 1),
        ylim=(low[1] - 1, high[1] + 1),
        zlim=(low[2] - 1, high[2] + 1),
    )
    ax.set_box_aspect(span + 2)
    ax.view_init(elev=38, azim=-65)
    success = report["navigation"] == "succeeded" and all(
        not a["first_failure"] for a in report["agents"]
    )
    name = report["scene"]["name"]
    partial = view == "regions" and any(s["truncated_layers"] & 4 for s in report.get("inspections", []))
    ax.set_title(
        f"{name}\nNavigation {'OK' if success else 'FAIL'} · {report['simulation_s']:.1f} s"
        + (" · capture partielle" if partial else ""),
        fontsize=9 if compact else 14,
        color="#177850" if success else "#c52e47",
    )
    ax.tick_params(labelsize=6 if compact else 9)
    from matplotlib.ticker import MaxNLocator

    ax.zaxis.set_major_locator(MaxNLocator(2 if compact else 4))
    ax.xaxis.set_major_locator(MaxNLocator(4 if compact else 6))
    ax.yaxis.set_major_locator(MaxNLocator(4 if compact else 6))
    if not compact:
        ax.set(xlabel="X (m)", ylabel="Y (m)", zlabel="Z (m)")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reports", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--view", choices=("navigation", "regions"), default="navigation")
    parser.add_argument("--minimum-region-edge", type=float, default=0,
                        help="Only display region boxes whose shortest edge reaches this world-space size")
    args = parser.parse_args()
    if not np.isfinite(args.minimum_region_edge) or args.minimum_region_edge < 0:
        parser.error("--minimum-region-edge must be finite and nonnegative")
    args.output.mkdir(parents=True, exist_ok=True)
    reports = []
    for path in sorted(args.reports.glob("*.json")):
        data = json.loads(path.read_text(encoding="utf-8-sig"))
        if "source_geometry" not in data:
            continue
        reports.append((path.stem, data))
    handles = [
        Line2D([], [], color=c, label=t, lw=3)
        for c, t in [
            ("#718496", "Terrain : triangles"),
            ("#18bca4", "Corridor : cellules retenues" if args.view == "navigation"
             else "Regions : couleurs par ID natif" +
             (f" · boites ≥ {args.minimum_region_edge:g} m" if args.minimum_region_edge else "")),
            ("#108ac2", "Trajet : calcul"),
            ("#ea9028", "Trace : mouvement execute"),
        ]
    ]
    if any(report.get("traffic", {}).get("observations") for _, report in reports):
        handles.append(Line2D([], [], color="#c63b51", label="Trafic : zones de cout observees", lw=2))
    for name, report in reports:
        fig = plt.figure(figsize=(12, 10), facecolor="#f4f6f8")
        fig.subplots_adjust(bottom=.17, top=.91)
        ax = fig.add_subplot(projection="3d")
        draw(ax, report, view=args.view, minimum_box_edge=args.minimum_region_edge)
        first = report["agents"][0]
        fig.text(
            0.5,
            0.09,
            f"Construction {report['build_ms']:.1f} ms · Recherche {first['query_ms']:.1f} ms · Vitesse max {first['maximum_speed_m_s']:.2f} m/s",
            ha="center",
            fontsize=10,
        )
        group = report.get("traffic", {}).get("group_routing", {})
        metric = first.get("traffic_routing", {})
        if group.get("enabled") and metric.get("checks", 0):
            fig.text(.5, .12,
                     f"Arbitrage collectif {metric['last_check_ms']:.3f} ms · "
                     f"{metric['checks']} comparaisons · {metric['switches']} changements",
                     ha="center", fontsize=10)
        fig.legend(handles=handles, loc="lower center", ncol=2, frameon=False)
        fig.savefig(args.output / (name + ".png"), dpi=130)
        plt.close(fig)
    if reports:
        columns = min(4, len(reports))
        rows = (len(reports) + columns - 1) // columns
        fig = plt.figure(figsize=(5 * columns, rows * 4.8), facecolor="#f4f6f8")
        for index, (_, report) in enumerate(reports):
            draw(
                fig.add_subplot(rows, columns, index + 1, projection="3d"), report, True, args.view,
                args.minimum_region_edge
            )
        fig.legend(handles=handles, loc="lower center", ncol=4, frameon=False)
        fig.subplots_adjust(
            top=0.88 if rows == 1 else 0.95, bottom=0.10 if rows == 1 else 0.035,
            left=0.035, right=0.965, hspace=0.25, wspace=0.05
        )
        fig.savefig(args.output / "catalog.png", dpi=110)
        plt.close(fig)
    print(f"{len(reports)} native reports rendered")


if __name__ == "__main__":
    main()
