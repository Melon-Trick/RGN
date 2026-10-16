"""Compare requested arrival regions and native reactive execution subsets."""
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


def render(before, after, output, configuration, *, after_label="Placement natif",
           heading="Regions demandees conservees - vue de dessus"):
    reports = [json.loads(path.read_text(encoding="utf-8")) for path in (before, after)]
    fig, axes = plt.subplots(1, 2, figsize=(13, 6), facecolor="#f5f7fa")
    points = np.concatenate([np.asarray(a["trail"])[:, :2] for r in reports for a in r["agents"]])
    minimum, maximum = points.min(axis=0), points.max(axis=0)
    for report in reports:
        for actor in report["scene"]["actors"]:
            radius = actor["controller"]["arrivalTolerance"] or actor["controller"]["waypointTolerance"]
            goal = np.asarray(actor["goal"])[:2]
            minimum = np.minimum(minimum, goal - radius)
            maximum = np.maximum(maximum, goal + radius)
    span = float(max(maximum - minimum))
    centre = (maximum + minimum) / 2
    for ax, report, title in zip(axes, reports, ("Avant", after_label)):
        geometry = np.asarray(report.get("source_geometry", []))
        if geometry.size:
            top = geometry[:, :, 2].mean(axis=1)
            colors = ["#c6cfd7" if z <= top.min() else "#627789" for z in top]
            ax.add_collection(PolyCollection(geometry[:, :, :2], facecolor=colors,
                                              edgecolor="none", alpha=.25))
        regions = set()
        for actor, definition in zip(report["agents"], report["scene"]["actors"]):
            trail = np.asarray(actor["trail"])
            ax.plot(trail[:, 0], trail[:, 1], color="#247da1", alpha=.65, lw=.7)
            end = trail[-1, :2]
            ax.scatter(*end, s=15, c="#c85a42" if actor["first_failure"] else "#172e46", zorder=5)
            radius = definition["controller"]["arrivalTolerance"] or definition["controller"]["waypointTolerance"]
            key = (*definition["goal"][:2], radius)
            if key not in regions:
                regions.add(key)
                ax.add_patch(Circle(key[:2], radius, fill=False, ec="#768393", ls="--", lw=1.1))
            subset = actor.get("arrival_subset")
            if subset:
                ax.add_patch(Circle(subset["position"][:2], subset["tolerance"],
                                    fill=False, ec="#009b82", lw=1.2, zorder=6))
        arrived = sum(a["arrival_s"] is not None for a in report["agents"])
        ax.set_title(f"{title} : {arrived}/{len(report['agents'])} arrives - {report['steps']} pas", fontsize=11)
        ax.set(xlim=(centre[0] - span*.54, centre[0] + span*.54),
               ylim=(centre[1] - span*.54, centre[1] + span*.54), xlabel="x (m)", ylabel="y (m)")
        ax.set_aspect("equal");ax.grid(alpha=.12)
    fig.suptitle(heading, fontsize=15)
    fig.text(.5, .91, configuration, ha="center", fontsize=10)
    fig.legend(handles=[Line2D([], [], color="#247da1", label="Trajet natif"),
                        Line2D([], [], marker="o", color="none", markerfacecolor="#172e46", label="Position finale"),
                        Line2D([], [], marker="o", color="none", markerfacecolor="#c85a42", label="Echec"),
                        Line2D([], [], color="#768393", ls="--", label="Region demandee"),
                        Line2D([], [], color="#009b82", label="Sous-region executee")],
               loc="lower center", ncol=5, frameon=False)
    fig.subplots_adjust(top=.85, bottom=.16, wspace=.21)
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=160);plt.close(fig)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--before", type=Path, required=True)
    parser.add_argument("--after", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--configuration", required=True)
    parser.add_argument("--after-label", default="Placement natif")
    parser.add_argument("--heading", default="Regions demandees conservees - vue de dessus")
    args = parser.parse_args()
    render(args.before, args.after, args.output, args.configuration,
           after_label=args.after_label, heading=args.heading)


if __name__ == "__main__":
    main()
