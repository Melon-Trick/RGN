"""Render retained native/editor wall replays with identical XY scaling."""

import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.collections import PolyCollection
from matplotlib.lines import Line2D
import numpy as np


def render(before, forward, reverse, destination):
    reports = [json.loads(path.read_text(encoding="utf-8-sig"))
               for path in (before, forward, reverse)]
    triangles = np.asarray(reports[0]["scene"]["triangles"])
    trails = [np.asarray(report["agents"][0]["trail"]) for report in reports]
    points = np.concatenate(trails)
    low, high = points[:, :2].min(axis=0) - 1, points[:, :2].max(axis=0) + 1
    plt.rcParams.update({"font.family": "DejaVu Sans", "font.size": 10})
    fig, axes = plt.subplots(1, 3, figsize=(13, 7), facecolor="#f5f7fa")
    for ax, report, trail, title in zip(
            axes, reports, trails, ("Avant · sens original", "Après · sens original", "Après · sens inverse")):
        terrain = PolyCollection(triangles[:, :, :2], cmap="Greys", edgecolors="none", alpha=.65)
        terrain.set_array(triangles[:, :, 2].mean(axis=1))
        terrain.set_clim(0, triangles[:, :, 2].max())
        ax.add_collection(terrain)
        ax.plot(trail[:, 0], trail[:, 1], color="#007c91", linewidth=2)
        ax.scatter(*trail[0, :2], color="#007c91", s=35, zorder=4)
        agent = report["agents"][0]
        failure = agent.get("first_failure")
        if failure:
            ax.scatter(*failure["position"][:2], color="#c43232", marker="x", s=70, zorder=5)
        else:
            ax.scatter(*trail[-1, :2], color="#16834b", marker="*", s=100, zorder=5)
        verdict = failure["code"] if failure else agent["navigation"]
        ax.set(title=f"{title}\n{verdict} · {report['steps']} pas\n"
                     f"{report['simulation_s']:.2f} s · {agent['distance_m']:.2f} m",
               xlabel="X (m)", ylabel="Y (m)", xlim=(low[0], high[0]), ylim=(low[1], high[1]))
        ax.set_aspect("equal")
        ax.grid(alpha=.15)
    fig.suptitle("Mur sculpté · positions réellement exécutées", fontsize=18)
    fig.legend(handles=[Line2D([], [], color="#007c91", label="Trajet exécuté / départ"),
                        Line2D([], [], color="#c43232", marker="x", ls="none", label="Premier échec"),
                        Line2D([], [], color="#16834b", marker="*", ls="none", label="Arrivée")],
               loc="lower center", bbox_to_anchor=(.5, .075), ncol=3, frameon=False)
    fig.text(.5, .035, "Windows Release · 60 Hz · capsule r = 0,4 m, h = 1,8 m · terrain : gris = hauteur",
             ha="center", color="#52637a")
    fig.text(.5, .01, "Support strict et balayages Jolt conservés ; pas une simulation de contact dynamique.",
             ha="center", color="#52637a")
    fig.tight_layout(rect=(0, .13, 1, .95))
    destination.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(destination, dpi=150)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("before", "forward", "reverse", "destination"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    render(args.before, args.forward, args.reverse, args.destination)
