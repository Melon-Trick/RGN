"""Render executed native group-navigation traces, not formation target estimates."""
import argparse
import csv
import re
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D
import numpy as np


def render(source, log, output, fine=False):
    with source.open(encoding="utf-8") as stream:
        rows = list(csv.DictReader(stream))
    measurements = re.findall(
        r"formation_group (?:fine=([01]) )?reverse=([01]) agents=(\d+) steps=(\d+) admission_ms=([\d.]+)",
        log.read_text(encoding="utf-8", errors="replace"))
    measurements = [(direction, count, steps, ms) for mode, direction, count, steps, ms in measurements
                    if int(mode or 0) == int(fine)]
    counts = {int(count) for _, count, _, _ in measurements}
    if not counts or len(measurements) != 2 * len(counts):
        raise ValueError("Completed native measurements in both directions are required")
    count = max(counts)
    traces = {}
    for direction in (0, 1):
        for agent in range(count):
            selected = [r for r in rows if int(r["reverse"]) == direction
                        and int(r["count"]) == count and int(r["agent"]) == agent
                        and int(r.get("fine", 0)) == int(fine)]
            data = np.asarray([[float(r[k]) for k in ("seconds", "x", "y", "z")]
                               for r in selected])
            if len(data) < 2 or not np.all(np.isfinite(data)) or np.any(np.diff(data[:, 0]) <= 0):
                raise ValueError("Finite executed traces with monotonic clocks are required")
            traces[direction, agent] = data
    all_positions = np.concatenate([data[:, 1:] for data in traces.values()])
    low, high = all_positions.min(axis=0) - 1, all_positions.max(axis=0) + 1
    fig = plt.figure(figsize=(14, 8), facecolor="#f4f7fa")
    view = fig.add_subplot(121, projection="3d")
    speed = fig.add_subplot(122)
    colors = plt.get_cmap("tab20")
    for agent in range(count):
        data = traces[0, agent]
        view.plot(*data[:, 1:].T, color=colors(agent), lw=1.8)
        view.scatter(*data[0, 1:], color=colors(agent), marker="o", s=20)
        view.scatter(*data[-1, 1:], color=colors(agent), marker="*", s=55)
    for direction in (0, 1):
        for agent in (0, 1):
            data = traces[direction, agent]
            velocities = np.linalg.norm(np.diff(data[:, 1:], axis=0), axis=1) / np.diff(data[:, 0])
            speed.plot(data[1:, 0], velocities, color=colors(agent),
                       ls="-" if direction == 0 else "--", alpha=1 if direction == 0 else .65)
    view.set(xlabel="X (m)", ylabel="Y (m)", zlabel="Z (m)",
             xlim=(low[0], high[0]), ylim=(low[1], high[1]), zlim=(low[2], high[2]),
             title=f"{count} agents · positions exécutées")
    view.set_box_aspect(high - low)
    view.view_init(elev=30, azim=-55)
    speed.set(xlabel="Temps simulé (s)", ylabel="Vitesse observée (m/s)",
              title="Deux profils · aller et retour", ylim=(0, None))
    speed.grid(alpha=.2)
    timings = [float(ms) for _, n, _, ms in measurements if int(n) == count]
    operation = "Affectation et admission" if fine else "Admission"
    fig.suptitle(f"Navigation coordonnée · {sum(int(n) for _, n, _, _ in measurements)} arrivées\n"
                 f"{operation} de {count} agents : {timings[0]:.2f} / {timings[1]:.2f} ms", fontsize=18)
    fig.legend(handles=[
        Line2D([], [], color="#526579", marker="o", ls="", label="Rond : premier pas"),
        Line2D([], [], color="#526579", marker="*", ls="", label="Étoile : arrivée"),
        Line2D([], [], color="#526579", ls="--", label="Tirets : retour"),
        Line2D([], [], color=colors(0), label="Bleu : profil 2 m/s"),
        Line2D([], [], color=colors(1), label="Bleu clair : profil 3 m/s"),
    ], loc="lower center", ncol=3, frameon=False)
    fig.subplots_adjust(top=.79, bottom=.18, left=.02, right=.98, wspace=.3)
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=150)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("log", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--fine", action="store_true", help="Show per-agent fine-route assignment runs")
    args = parser.parse_args()
    render(args.source, args.log, args.output, args.fine)
