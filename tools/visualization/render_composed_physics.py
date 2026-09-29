"""Render measured Studio model/action replays; never simulate motion in Python."""

import argparse
import gzip
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.lines import Line2D
from matplotlib.collections import LineCollection, PolyCollection


def read(path):
    opener = gzip.open if path.suffix == ".gz" else open
    with opener(path, "rt", encoding="utf-8") as stream:
        return json.load(stream)


def find(folder, name):
    plain = folder / name
    return plain if plain.exists() else folder / (name + ".gz")


def render(folder, output, world, configuration):
    cases = []
    for mode in ("reserved", "traffic"):
        for direction in ("forward", "reverse"):
            label = f"{world}-{direction}-{mode}"
            report = read(find(folder, label + "-run.json"))
            trace = read(find(folder, label + "-trace.json"))
            if report["navigation"] != "succeeded" or any(
                agent["first_failure"] for agent in report["agents"]
            ):
                raise ValueError(f"Failed native replay: {label}")
            rows = [row for row in trace["trace"] if row["actor"] == 0]
            points = np.asarray([row["position"] for row in rows])
            if not np.isfinite(points).all() or len(rows) < 2:
                raise ValueError(f"Invalid native trace: {label}")
            cases.append((mode, direction, report, trace, rows, points))

    geometry = np.asarray(cases[0][2]["source_geometry"])
    all_points = np.concatenate([case[-1] for case in cases])
    horizontal = int(np.argmax(np.ptp(all_points[:, :2], axis=0)))
    projection = [horizontal, 2]
    flat = all_points[:, projection]
    lower, upper = flat.min(axis=0), flat.max(axis=0)
    extent = np.maximum(upper - lower, 1)
    lower, upper = lower - extent * .08, upper + extent * .08
    colors = {False: "#1685a1", True: "#d77a16"}
    limits = [case[2]["scene"]["actors"][0]["profile"]["maximumSpeed"] for case in cases]
    if len(set(limits)) != 1:
        raise ValueError("Expected a common configured model speed limit")
    speed_limit = limits[0]
    max_time = max(case[3]["seconds"] for case in cases)
    max_speed = max(np.linalg.norm([r["velocity"] for r in case[4]], axis=1).max()
                    for case in cases)
    figure, axes = plt.subplots(4, 2, figsize=(14, 10), facecolor="#f5f7fa")
    figure.subplots_adjust(top=.86, bottom=.13, left=.06, right=.975, hspace=.9, wspace=.21)
    for index, (mode, direction, _, trace, rows, points) in enumerate(cases):
        axis, speed_axis = axes[index]
        axis.set_facecolor("#f5f7fa")
        axis.add_collection(PolyCollection(geometry[:, :, projection], facecolor="#9ba8b2",
                                            alpha=.18, edgecolor="#778795", linewidth=.25))
        flat = points[:, projection]
        segments = np.stack((flat[:-1], flat[1:]), axis=1)
        line_colors = [colors[rows[i]["action"] or rows[i + 1]["action"]]
                       for i in range(len(rows) - 1)]
        axis.add_collection(LineCollection(segments, colors=line_colors, linewidths=2.4))
        axis.scatter(*flat[0], color="#1685a1", s=25, marker="o", zorder=3)
        axis.scatter(*flat[-1], color="#172f43", s=65, marker="*", zorder=3)
        axis.set(xlim=(lower[0], upper[0]), ylim=(lower[1], upper[1]),
                 xlabel=("X" if horizontal == 0 else "Y") + " (m)", ylabel="Z (m)")
        axis.set_aspect("equal", adjustable="box")
        name = "Réservations + reprise" if mode == "reserved" else "Arbitrage individuel"
        way = "Aller" if direction == "forward" else "Retour"
        axis.set_title(f"{name} · {way} · {trace['seconds']:.2f} s · {trace['actions']} action(s)",
                       fontsize=10, pad=5)
        times = np.asarray([row["seconds"] for row in rows])
        speeds = np.linalg.norm([row["velocity"] for row in rows], axis=1)
        continuous = np.asarray([row["measured"] for row in rows])
        speed_axis.plot(times, np.where(continuous, speeds, np.nan), color=colors[False], lw=1.8)
        speed_axis.plot(times, np.where(~continuous, speeds, np.nan), color=colors[True], lw=1.8)
        speed_axis.axhline(speed_limit, color="#667787", lw=.7, ls="--")
        speed_axis.set(xlim=(0, max_time), ylim=(0, max_speed * 1.1),
                       xlabel="Temps (s)", ylabel="Vitesse (m/s)")
        speed_axis.grid(alpha=.18)
        speed_axis.set_title(
            f"Maxima modèle : v {trace['peak_speed']:.3f} · "
            f"a {trace['peak_acceleration']:.3f} · j {trace['peak_jerk']:.3f}", fontsize=10)
    figure.suptitle(f"Modèle véhicule et actions · {world}", fontsize=19, weight="bold", y=.97)
    figure.text(.5, .925, configuration, ha="center", fontsize=10, color="#334a5e")
    figure.legend(handles=[Line2D([], [], color=colors[False], lw=3, label="Modèle continu"),
                           Line2D([], [], color=colors[True], lw=3, label="Action et transition"),
                           Line2D([], [], color="#172f43", marker="*", ls="", label="Arrivée"),
                           Line2D([], [], color="#667787", ls="--", label=f"Limite du modèle : {speed_limit:g} m/s")],
                  loc="lower center", bbox_to_anchor=(.5, .049), ncol=4, frameon=False)
    figure.text(.5, .025,
                "Réception inélastique · pas 1/60 s · vues de profil à échelles communes · "
                "a en m/s², j en m/s³", ha="center", fontsize=9)
    output.mkdir(parents=True, exist_ok=True)
    figure.savefig(output / (world + ".png"), dpi=150, facecolor=figure.get_facecolor())
    plt.close(figure)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--configuration", required=True)
    args = parser.parse_args()
    for world in ("ladder-loading-dock", "parkour-islands"):
        render(args.input, args.output, world, args.configuration)
