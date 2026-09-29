"""Plot native crowd traces and their recorded configuration; never simulate motion."""

import argparse
import csv
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D
from matplotlib.patches import Circle
import numpy as np


def render(trace, report, output):
    data = json.loads(report.read_text(encoding="utf-8"))
    with trace.open(encoding="utf-8", newline="") as stream:
        rows = list(csv.DictReader(stream))
    if not rows:
        raise ValueError("Empty native trace")
    actors = data["scene"]["actors"]
    values = {key: np.array([float(row[key]) for row in rows]) for key in rows[0]}
    if not all(np.isfinite(value).all() for value in values.values()):
        raise ValueError("Non-finite native trace")
    ids = sorted(set(values["agent"].astype(int)))
    if ids != list(range(len(actors))):
        raise ValueError("Trace and scene actors disagree")
    background, ink = "#f4f7fa", "#203246"
    fig = plt.figure(figsize=(15, 10), facecolor=background)
    grid = fig.add_gridspec(3, 2, width_ratios=(1.25, 1))
    spatial = fig.add_subplot(grid[:, 0])
    charts = [fig.add_subplot(grid[index, 1]) for index in range(3)]
    quantities = (("speed", "maximumSpeed", "Vitesse (m/s)"),
                  ("acceleration", "maximumAcceleration", "Accélération (m/s²)"),
                  ("jerk", "maximumJerk", "Jerk (m/s³)"))
    palette = plt.get_cmap("turbo")
    for index in ids:
        selected = values["agent"] == index
        times = values["seconds"][selected]
        if len(times) < 2 or not np.all(np.diff(times) > 0):
            raise ValueError("Native actor timestamps must increase")
        color = palette(index / max(1, len(ids) - 1))
        x, y = values["x"][selected], values["y"][selected]
        spatial.plot(x, y, color=color, linewidth=1.2, alpha=.8)
        spatial.scatter(x[0], y[0], s=15, color=color)
        spatial.add_patch(Circle((x[-1], y[-1]), actors[index]["profile"]["radius"],
                                 color=color, alpha=.7))
        for axis, (quantity, limit, label) in zip(charts, quantities):
            maximum = actors[index]["profile"][limit]
            if quantity == "acceleration":
                maximum = min(maximum, actors[index]["profile"]["maximumDeceleration"])
            axis.plot(times, values[quantity][selected], color=color, linewidth=.7, alpha=.5)
            axis.axhline(maximum, color=ink, linestyle="--", linewidth=.6, alpha=.2)
            axis.set_ylabel(label)
    goal = actors[0]["goal"]
    radius = actors[0]["controller"]["arrivalTolerance"]
    spatial.add_patch(Circle(goal[:2], radius, fill=False, color=ink, linestyle="--"))
    spatial.scatter(*goal[:2], marker="+", color=ink, s=70)
    spatial.set(xlabel="X (m)", ylabel="Y (m)", title="Trajets et corps à l’arrêt · vue du dessus")
    spatial.set_aspect("equal", adjustable="box")
    for axis in [spatial, *charts]:
        axis.grid(alpha=.18)
    for axis in charts:
        axis.set_xlim(0, max(values["seconds"]))
        axis.set_ylim(bottom=0)
    charts[-1].set_xlabel("Temps simulé (s)")
    algorithm = {0: "LPA* inversé", 1: "D* Lite", 2: "Bellman–Ford"}[
        actors[0]["incremental"]["algorithm"]]
    domain = {"ground": "Sol", "volume": "Vol"}[actors[0]["navigation_domain"]]
    arrivals = sum(agent["navigation"] == "succeeded" for agent in data["agents"])
    fig.suptitle(f"{domain} · {len(ids)} agents · {algorithm}", x=.07, ha="left",
                 fontsize=24, fontweight="bold", color=ink)
    fig.text(.07, .91, f"{arrivals}/{len(ids)} arrivées · {data['simulation_s']:.2f} s simulées · "
             f"construction {data['build_ms']:.1f} ms · dernier pas {data['last_step_ms']:.2f} ms",
             color=ink, fontsize=12)
    fig.legend(handles=[Line2D([], [], color="#00879a", label="Couleur · un agent"),
                        Line2D([], [], color="#00879a", marker="o", linestyle="none",
                               label="Disque final · rayon corporel"),
                        Line2D([], [], color=ink, linestyle="--",
                               label="Pointillés · zone d’arrivée / limites physiques")],
               loc="lower center", ncol=3, frameon=False)
    fig.subplots_adjust(top=.84, bottom=.10, left=.07, right=.96, hspace=.25, wspace=.3)
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=150, facecolor=background)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace", type=Path)
    parser.add_argument("report", type=Path)
    parser.add_argument("output", type=Path)
    options = parser.parse_args()
    render(options.trace, options.report, options.output)
