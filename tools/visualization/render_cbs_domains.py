"""Render recorded CBS corpus positions and speeds; no motion is simulated."""
import argparse
import csv
import gzip
import re
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


def render(trace, log, output, scene="Dungeon"):
    opener = gzip.open if trace.suffix == ".gz" else open
    with opener(trace, "rt", encoding="utf8", newline="") as stream:
        rows = list(csv.DictReader(stream))
    values = {key: np.array([float(row[key]) for row in rows]) for key in rows[0]}
    if not all(np.isfinite(value).all() for value in values.values()):
        raise ValueError("Non-finite native trace")
    counts = set(values["group"].astype(int))
    if len(counts) != 1:
        raise ValueError("One group size per figure is required")
    count = counts.pop()
    metrics = re.findall(r"admissions=(\d+) expansions=(\d+).*?predicted_cost=([\d.]+).*?"
                         r"phase=(\d+) direction=(\d+).*?arrivals=(\d+).*?separation=([\d.]+)",
                         log.read_text(encoding="utf8"), re.S)
    measured = {(int(phase), int(direction)): (int(nodes), int(work), float(cost), int(arrivals), float(separation))
                for nodes, work, cost, phase, direction, arrivals, separation in metrics}
    background, ink = "#f4f7fa", "#203246"
    fig, axes = plt.subplots(4, 2, figsize=(13, 14), facecolor=background,
                             gridspec_kw={"width_ratios": (1.15, 1)})
    palette = plt.get_cmap("turbo")
    low = np.array([values["x"].min(), values["y"].min()])
    high = np.array([values["x"].max(), values["y"].max()])
    center = (low + high) / 2
    half = max(high - low) * .56
    maximum_time = values["time"].max()
    maximum_speed = values["speed"].max()
    for row, (phase, direction) in enumerate(((0, 0), (0, 1), (1, 0), (1, 1))):
        spatial, speed = axes[row]
        selected = (values["phase"] == phase) & (values["direction"] == direction)
        for agent in range(count):
            mask = selected & (values["agent"] == agent)
            times = values["time"][mask]
            if len(times) < 2 or not np.all(np.diff(times) > 0):
                raise ValueError("Each actor needs a strictly ordered native trace")
            x, y = values["x"][mask], values["y"][mask]
            color = palette(agent / max(1, count - 1))
            spatial.plot(x, y, color=color, lw=1, alpha=.8)
            spatial.scatter(x[0], y[0], color=color, marker="s", s=13)
            spatial.scatter(x[-1], y[-1], color=color, marker="o", s=20)
            speed.plot(times, values["speed"][mask], color=color, lw=.8, alpha=.8)
        nodes, work, cost, arrivals, separation = measured[phase, direction]
        title = ("Monde édité" if phase else "Monde original") + (" · retour" if direction else " · aller")
        spatial.set_title(title, loc="left", fontsize=11, weight="bold", color=ink)
        spatial.set(xlim=(center[0]-half, center[0]+half), ylim=(center[1]-half, center[1]+half),
                    xlabel="x (m)", ylabel="y (m)", aspect="equal")
        speed.set(xlim=(0, maximum_time), ylim=(0, maximum_speed*1.1), xlabel="Temps (s)", ylabel="Vitesse (m/s)")
        speed.set_title(f"{arrivals}/{count} arrivées · coût {cost:g} s · séparation ≥ {separation:.3f} m", fontsize=10)
        speed.text(.02, .93, f"{nodes} admissions · {work:,} expansions".replace(",", " "),
                   transform=speed.transAxes, fontsize=9, color=ink)
        for axis in (spatial, speed):
            axis.set_facecolor("white")
            axis.grid(alpha=.18)
    fig.suptitle(f"{scene} · {count} agents · CBS à contraintes relatives", fontsize=18, weight="bold", y=.987)
    fig.text(.5, .958, "Optimum sur le catalogue testé · replays natifs · plafond inchangé de 16 millions d’expansions",
             ha="center", fontsize=10, color=ink)
    fig.text(.5, .012, "Une couleur par agent · carré : départ · cercle : arrivée · projection xy à échelles communes · séparation mesurée en 3D",
             ha="center", fontsize=9, color=ink)
    fig.tight_layout(rect=(0, .03, 1, .945), h_pad=2.2)
    fig.savefig(output, dpi=150, facecolor=background)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace", type=Path)
    parser.add_argument("log", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--scene", default="Dungeon")
    args = parser.parse_args()
    render(args.trace, args.log, args.output, args.scene)
