"""Compare measured Ground arrival traces using shared crowd colours and geometry."""
import argparse
from pathlib import Path
import sys

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.collections import PolyCollection
from matplotlib.lines import Line2D
from matplotlib.patches import Circle
import numpy as np

from render_crowd_matrix import color, load

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "modules/rgn-studio"))
from campaign.outcomes import summarize_outcomes


def render(before, after, output, title="Ground · région finale du suivi discret",
           after_label="Correctif", side_by_side=False, terminal_observations=False):
    captures = [load(before), load(after)]
    outcomes = [summarize_outcomes(report["agents"]) for _, report in captures]
    if terminal_observations and any(row["observed_terminals"] is None for row in outcomes):
        raise ValueError("Terminal rendering requires complete native terminal observations")
    points = [point[:2] for _, report in captures for agent in report["agents"]
              for point in agent["trail"]]
    for scene, _ in captures:
        for actor in scene["actors"]:
            radius = actor["controller"]["arrivalTolerance"]
            points.extend([[actor["goal"][0] - radius, actor["goal"][1] - radius],
                           [actor["goal"][0] + radius, actor["goal"][1] + radius]])
    points = np.asarray(points)
    margin = 2 * max(actor["profile"]["radius"] for scene, _ in captures
                     for actor in scene["actors"])
    lower, upper = points.min(axis=0) - margin, points.max(axis=0) + margin
    size = (9, 11) if side_by_side else (13, 9)
    if side_by_side:
        panel_width = size[0] / len(captures)
        aspect = (upper[1] - lower[1]) / (upper[0] - lower[0])
        size = (size[0], min(size[1], max(panel_width, panel_width * aspect)))
    figure, axes = plt.subplots(1 if side_by_side else 2, 2 if side_by_side else 1,
                                figsize=size, sharex=True, sharey=True,
                                facecolor="#f4f7fa")
    for ax, (scene, report), label, outcome in zip(
            axes, captures, ("Référence", after_label), outcomes):
        ax.add_collection(PolyCollection([[p[:2] for p in t] for t in scene["triangles"]],
                                         facecolor="#e0e6eb", edgecolors="none"))
        for goal, radius in {(tuple(a["goal"]), a["controller"]["arrivalTolerance"])
                             for a in scene["actors"]}:
            ax.add_patch(Circle(goal[:2], radius, fill=False, color="#7c8698", linestyle="--"))
        for actor, config in zip(report["agents"], scene["actors"]):
            trail = np.asarray(actor["trail"])
            ax.plot(trail[:, 0], trail[:, 1], color=color(actor), lw=1.5)
            ax.add_patch(Circle(trail[-1, :2], config["profile"]["radius"], color=color(actor)))
        arrived = outcome["observed_terminals"] if terminal_observations else outcome["arrived"]
        metric = "au repos" if terminal_observations else "arrivées (rapport)"
        heading = label + ("\n" if side_by_side else " · ")
        ax.set(xlim=(lower[0], upper[0]), ylim=(lower[1], upper[1]), ylabel="Y (m)",
               title=f"{heading}{arrived}/{len(report['agents'])} {metric} · "
                     f"{report['simulation_s']:.2f} s simulées")
        ax.set_aspect("equal")
        ax.grid(alpha=.15)
    axes[-1].set_xlabel("X (m)")
    if side_by_side:
        axes[0].set_xlabel("X (m)")
    figure.suptitle(title, fontsize=18)
    figure.legend(handles=[Line2D([], [], color="#138b88", label="Arrivé sans alerte"),
                           Line2D([], [], color="#d3414f", label="Alerte conservée"),
                           Line2D([], [], color="#c88322", label="Non terminé"),
                           Line2D([], [], color="#7c8698", linestyle="--", label="Région finale")],
                  loc="lower center", ncol=4, frameon=False)
    figure.tight_layout(rect=(0, .05, 1, .96))
    output.parent.mkdir(parents=True, exist_ok=True)
    figure.savefig(output, dpi=130)
    plt.close(figure)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before", type=Path)
    parser.add_argument("after", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--title", default="Ground · région finale du suivi discret")
    parser.add_argument("--after-label", default="Correctif")
    parser.add_argument("--side-by-side", action="store_true")
    parser.add_argument("--terminal-observations", action="store_true",
                        help="Count final native parked/rest states; failure colours stay unchanged")
    args = parser.parse_args()
    render(args.before, args.after, args.output, args.title, args.after_label, args.side_by_side,
           args.terminal_observations)
