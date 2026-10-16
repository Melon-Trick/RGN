"""Compare measured upright-capsule Studio trails and independent audit metrics."""
import argparse
import json
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.collections import PolyCollection
from matplotlib.lines import Line2D
from matplotlib.patches import Circle


def render(reference, candidate, summary, output):
    reports = [json.loads(p.read_text(encoding="utf-8")) for p in (reference, candidate)]
    audits = {r["role"]: r["audit"] for r in json.loads(summary.read_text(encoding="utf-8"))}
    points = [p for report in reports for actor in report["agents"] for p in actor["trail"]]
    configs = reports[1]["scene"]["actors"]
    for config in configs:
        goal, radius = config["goal"], config["controller"]["arrivalTolerance"]
        points.extend([[goal[0] - radius, goal[1] - radius],
                       [goal[0] + radius, goal[1] + radius]])
    padding = max(a["profile"]["height"] for a in configs)
    limits = [(min(p[i] for p in points) - padding, max(p[i] for p in points) + padding)
              for i in range(2)]
    figure, axes = plt.subplots(1, 3, figsize=(16, 6), facecolor="#f4f7fa")
    labels = ("Avant : sphères englobantes", "Après : projection certifiée")
    for axis, report, title, role in zip(axes, reports, labels, ("reference", "candidate")):
        polygons = [[p[:2] for p in triangle] for triangle in report["scene"]["triangles"]]
        axis.add_collection(PolyCollection(polygons, facecolor="#e1e7ed", edgecolors="none",
                                           rasterized=True))
        regions = {(tuple(a["goal"]), a["controller"]["arrivalTolerance"])
                   for a in report["scene"]["actors"]}
        for goal, radius in regions:
            axis.add_patch(Circle(goal[:2], radius, fill=False, color="#59667a", linestyle="--"))
        for actor, config in zip(report["agents"], report["scene"]["actors"]):
            trail = actor["trail"]
            color = "#138b88" if actor["arrival_s"] is not None else "#c88322"
            axis.plot([p[0] for p in trail], [p[1] for p in trail], color=color, lw=.8, alpha=.7)
            axis.add_patch(Circle(trail[-1][:2], config["profile"]["radius"], color=color, alpha=.8))
            axis.scatter(*config["goal"][:2], marker="x", color="#59667a", s=20)
        arrived = sum(a["arrival_s"] is not None for a in report["agents"])
        gap = audits[role]["minimum_swept_clearance_m"]
        axis.set(title=f"{title}\n{arrived}/{len(report['agents'])} arrivées · {report['simulation_s']:.2f} s simulées\n"
                       f"Séparation minimale : {gap * 1000:.3f} mm",
                 xlim=limits[0], ylim=limits[1], xlabel="X (m)", ylabel="Y (m)")
        axis.set_aspect("equal")
        axis.grid(alpha=.15)
    for report, label, color in zip(reports, labels, ("#c88322", "#138b88")):
        times = sorted(a["arrival_s"] for a in report["agents"] if a["arrival_s"] is not None)
        axes[2].step([0] + times + [report["simulation_s"]],
                     [0] + list(range(1, len(times) + 1)) + [len(times)], where="post", label=label,
                     color=color)
    axes[2].set(title="Arrivées observées", xlabel="Temps simulé (s)", ylabel="Agents arrivés",
                ylim=(0, len(configs) + 1))
    axes[2].legend(fontsize=8)
    axes[2].grid(alpha=.15)
    profile = configs[0]["profile"]
    figure.suptitle(f"Capsules réactives · rayon {profile['radius']:.2f} m · hauteur {profile['height']:.2f} m\n"
                   "Prévision d’arrêt · réservations désactivées · budgets historiques", fontsize=14)
    figure.legend(handles=[Line2D([], [], color="#138b88", label="Vert : arrivé"),
                           Line2D([], [], color="#c88322", label="Orange : bloqué ou en attente"),
                           Line2D([], [], linestyle="--", color="#59667a", label="Région finale"),
                           Line2D([], [], marker="x", linestyle="none", color="#59667a", label="Croix : buts")],
                  loc="lower center", ncol=4, frameon=False)
    figure.tight_layout(rect=(0, .06, 1, .88))
    output.parent.mkdir(parents=True, exist_ok=True)
    figure.savefig(output, dpi=130)
    plt.close(figure)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("summary", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    render(args.reference, args.candidate, args.summary, args.output)
