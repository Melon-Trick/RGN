"""Plot retained native Studio trails and refusals; never simulate movement."""

import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D
import numpy as np


def render(campaign, output, context):
    qualification = json.loads((campaign / "qualification.json").read_text(encoding="utf-8"))
    rows = [row for row in qualification["rows"] if not row["case"].endswith("and-finish")]
    captures = [json.loads((campaign / row["case"] / "report.json").read_text(encoding="utf-8"))
                for row in rows]
    points = np.concatenate([np.asarray(agent["trail"])[:, :2]
                             for capture in captures for agent in capture["agents"]])
    low, high = points.min(axis=0), points.max(axis=0)
    padding = max(high - low) * .05
    fig, axes = plt.subplots(1, len(rows), figsize=(5 * len(rows), 3.8), squeeze=False)
    fig.subplots_adjust(top=.72, bottom=.35, wspace=.3)
    for axis, row, capture in zip(axes[0], rows, captures):
        for agent in capture["agents"]:
            trail = np.asarray(agent["trail"])
            completed = agent["arrival_s"] is not None
            color = "#087f8c" if completed else "#b46924"
            axis.plot(*trail[:, :2].T, color=color, alpha=.18, linewidth=.65)
            axis.scatter(*trail[-1, :2], color=color, s=14, marker="o" if completed else "x")
        guidance = capture["stationary_guidance"]
        preparation = guidance.get("movement_preparation")
        detail = (f"{preparation['physical_steps']} pas de préparation"
                  if preparation else "sans autorisation de modes")
        axis.set(title=f"{row['case'].split('-counterflow')[0]} · {row['arrivals']}/64 arrivées\n"
                       f"{guidance['publications']} publication(s) · statut {guidance['status']}\n{detail}",
                 xlim=(low[0] - padding, high[0] + padding),
                 ylim=(low[1] - padding, high[1] + padding), xlabel="X (m)", ylabel="Y (m)")
        axis.set_aspect("equal")
        axis.grid(alpha=.15)
        axis.title.set_fontsize(10)
    fig.suptitle("Grands rejeux natifs · progression collective toujours incomplète", fontsize=15)
    fig.legend(handles=[Line2D([], [], color="#087f8c", marker="o", label="Arrivée émise"),
                        Line2D([], [], color="#b46924", marker="x", label="Sans arrivée émise")],
               loc="lower center", bbox_to_anchor=(.5, .12), ncol=2, frameon=False)
    fig.text(.5, .025, context + " · 3 600 pas originaux · mêmes axes\n"
             "Traînées et positions natives ; aucune nouvelle trajectoire calculée par ce rendu.",
             ha="center", fontsize=9)
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=145, bbox_inches="tight")
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("campaign", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--context", required=True, help="Actual platform and mode grant")
    arguments = parser.parse_args()
    render(arguments.campaign, arguments.output, arguments.context)
