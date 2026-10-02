"""Render actual Studio traces for all cases, including blocked crowds."""
import argparse
import json
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.collections import PolyCollection
from matplotlib.lines import Line2D
from matplotlib.patches import Circle
import numpy as np


def load(directory):
    return (json.loads((directory / "scene.json").read_text(encoding="utf-8")),
            json.loads((directory / "report.json").read_text(encoding="utf-8")))


def color(actor):
    return "#d3414f" if actor["first_failure"] else "#138b88" if actor["arrival_s"] is not None else "#c88322"


def render(root, output):
    summaries = json.loads((root / "summary.json").read_text(encoding="utf-8"))
    figure, axes = plt.subplots(3, 3, figsize=(15, 16), facecolor="#f4f7fa")
    for ax, summary in zip(axes.flat, summaries):
        scene, report = load(root / summary["case"])
        polygons = [[point[:2] for point in triangle] for triangle in scene["triangles"]]
        ax.add_collection(PolyCollection(polygons, facecolor="#e0e6eb", edgecolors="none", rasterized=True))
        regions = {(tuple(a["goal"]), a["controller"]["arrivalTolerance"]) for a in scene["actors"]}
        for goal, radius in regions:
            ax.add_patch(Circle(goal[:2], radius, fill=False, color="#7c8698", linestyle="--", lw=1))
        for actor, config in zip(report["agents"], scene["actors"]):
            points = np.asarray(actor["trail"])
            ax.plot(points[:, 0], points[:, 1], color=color(actor), lw=.7, alpha=.65)
            ax.add_patch(Circle(points[-1, :2], config["profile"]["radius"], color=color(actor)))
        status = "RÉUSSI" if summary["passed"] else "BLOQUÉ"
        title = summary["title"].split(" · rotation")[0] + (" · projection XY" if summary["case"] == "flight64" else "")
        ax.set_title(f"{title}\n{status} · {summary['arrived']}/{summary['agents']} · {summary['simulation_s']:.2f} s simulées",
                     fontsize=11, fontweight="bold", color="#157b77" if summary["passed"] else "#aa3444")
        lower, upper = scene["bounds"]
        ax.set(xlim=(lower[0] - 1, upper[0] + 1), ylim=(lower[1] - 1, upper[1] + 1),
               xlabel="X (m)", ylabel="Y (m)")
        ax.set_aspect("equal")
        ax.grid(alpha=.13)
        ax.text(.03, .03, f"Construction {summary['build_ms']:.1f} ms · dernier pas {summary['last_step_ms']:.2f} ms",
                transform=ax.transAxes, fontsize=8, bbox={"facecolor": "white", "alpha": .85, "edgecolor": "none"})
    variation = " · rotation 90°, translation (48, −24)" if summaries[0].get("transform") == "quarter-turn" else ""
    figure.suptitle("Foules · neuf scènes natives distinctes" + variation, x=.05, ha="left", fontsize=18, fontweight="bold")
    figure.legend(handles=[Line2D([], [], color="#138b88", label="Vert : arrivé"),
                           Line2D([], [], color="#c88322", label="Orange : en attente"),
                           Line2D([], [], color="#d3414f", label="Rouge : échec détecté"),
                           Line2D([], [], color="#7c8698", linestyle="--", label="Pointillés : région d’arrivée")],
                  loc="lower center", ncol=4, frameon=False)
    figure.tight_layout(rect=(0, .035, 1, .96), h_pad=2)
    output.parent.mkdir(parents=True, exist_ok=True)
    figure.savefig(output, dpi=130)
    plt.close(figure)


def flight(root, output):
    scene, report = load(root / "flight64")
    figure = plt.figure(figsize=(12, 9), facecolor="#f4f7fa")
    ax = figure.add_subplot(projection="3d")
    for actor in report["agents"]:
        p = np.asarray(actor["trail"])
        ax.plot(p[:, 0], p[:, 1], p[:, 2], color=color(actor), lw=1)
        ax.scatter(*p[-1], color=color(actor), s=12)
    a = scene["actors"][0]
    g, r = a["goal"], a["controller"]["arrivalTolerance"]
    u, v = np.meshgrid(np.linspace(0, 2 * np.pi, 32), np.linspace(0, np.pi, 17))
    ax.plot_wireframe(g[0] + r * np.cos(u) * np.sin(v), g[1] + r * np.sin(u) * np.sin(v),
                      g[2] + r * np.cos(v), color="#7c8698", alpha=.25, linewidth=.5)
    ax.set(xlim=(g[0] - 20, g[0] + 20), ylim=(g[1] - 20, g[1] + 20), zlim=(-2, 12),
           xlabel="X (m)", ylabel="Y (m)", zlabel="Z (m)")
    ax.set_box_aspect((40, 40, 14))
    ax.view_init(elev=30, azim=-55)
    arrived = sum(a["arrival_s"] is not None for a in report["agents"])
    ax.set_title(f"Vol · {arrived}/64 arrivées · {report['simulation_s']:.2f} s simulées\nTraces : positions observées · sphère : région d’arrivée", fontsize=14)
    figure.tight_layout()
    figure.savefig(output, dpi=130)
    plt.close(figure)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reports", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    render(args.reports, args.output)
    flight(args.reports, args.output.with_stem(args.output.stem + "-flight"))
