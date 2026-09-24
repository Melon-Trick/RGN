"""Plot allocated schedules and observed motion exported by the shared Studio runner."""

import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.lines import Line2D


def render(initial, executed, output, environment):
    planned = json.loads(initial.read_text(encoding="utf-8"))
    actual = json.loads(executed.read_text(encoding="utf-8"))
    if actual["navigation"] != "succeeded":
        raise ValueError("Expected a successful native execution report")
    if len(planned["agents"]) != len(actual["agents"]):
        raise ValueError("The reports describe different groups")
    dt = actual["time_step_s"]
    background, ink = "#f4f7fa", "#203246"
    colors = ("#00879a", "#ce811e", "#9755bb", "#407ccb")
    fig, (map_axis, speed_axis) = plt.subplots(1, 2, figsize=(13, 7), facecolor=background)
    fig.subplots_adjust(top=.78, bottom=.26, wspace=.25)
    for allocation in planned["reservations"]["agents"]:
        index = allocation["index"]
        color = colors[index % len(colors)]
        points = np.asarray([p["position"] for p in allocation["points"]])
        trail = np.asarray(actual["agents"][index]["trail"])
        if len(trail) < 2 or actual["agents"][index]["first_failure"]:
            raise ValueError("Missing executed motion or failed reservation")
        map_axis.plot(points[:, 0], points[:, 1], color=color, lw=5, alpha=.25)
        map_axis.plot(trail[:, 0], trail[:, 1], color=color, lw=1.8)
        map_axis.scatter(*trail[0, :2], color=color, marker="o", s=60)
        map_axis.scatter(*trail[-1, :2], color=color, marker="*", s=130)
        times = actual.get("report_start_s", 0) + np.arange(1, len(trail)) * dt
        speed = np.linalg.norm(np.diff(trail, axis=0), axis=1) / dt
        speed_axis.plot(times, speed, color=color, lw=2, label=f"Agent {index + 1}")
    map_axis.set(xlabel="X (m)", ylabel="Y (m)", title="Trajets réservés")
    map_axis.set_aspect("equal", adjustable="datalim")
    speed_axis.set(xlabel="Temps simulé (s)", ylabel="Vitesse observée (m/s)",
                   title="Attente, déplacement, freinage", ylim=(0, None))
    speed_axis.legend(frameon=False)
    recovery = actual["reservations"].get("recovery_successes", 0)
    if recovery:
        latest = actual["reservations"]["recovery_seconds"]
        speed_axis.axvline(latest, color=ink, lw=1, ls="--")
        speed_axis.annotate("Recalage", (latest, speed_axis.get_ylim()[1]),
                            xytext=(5, -14), textcoords="offset points", color=ink)
    for axis in (map_axis, speed_axis):
        axis.grid(alpha=.2)
    fig.text(.07, .93, "Studio · horaires exécutés", fontsize=23, color=ink, weight="bold")
    fig.text(.07, .87, f"{len(actual['agents'])} arrivées · {actual['steps']} pas · "
             f"{actual['simulation_s']:.2f} s simulées · {environment}", color=ink, fontsize=12)
    fig.legend(handles=[
        Line2D([], [], color="#536777", lw=5, alpha=.25, label="Bande : horaire alloué"),
        Line2D([], [], color="#536777", lw=1.8, label="Ligne : mouvement exécuté"),
        Line2D([], [], color="#536777", marker="o", ls="", label="Rond : départ"),
        Line2D([], [], color="#536777", marker="*", ls="", label="Étoile : arrivée")],
        loc="lower center", bbox_to_anchor=(.5, .085), ncol=2, frameon=False)
    recovery_label = (f" · {recovery} recalage(s) · dernier {actual['reservations']['recovery_ms']:.2f} ms"
                      if recovery else "")
    fig.text(.07, .025, f"Construction {actual['build_ms']:.2f} ms · "
             f"Dernier pas {actual['last_step_ms']:.3f} ms{recovery_label}", color=ink, fontsize=11)
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=150, facecolor=background)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("initial", type=Path)
    parser.add_argument("executed", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--environment", required=True)
    args = parser.parse_args()
    render(args.initial, args.executed, args.output, args.environment)
