"""Plot a conditional Ground repair from native all-body physical observations."""
import argparse
import json
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D
from matplotlib.patches import Circle
import numpy as np


def render(folder, output, actor, zoom):
    read = lambda name: json.loads((folder / name).read_text(encoding="utf-8"))
    capture, result, audit = read("final.json"), read("result.json"), read("collective-audit.json")
    actors = capture["actors"]
    pending = [a["index"] for a in actors if not (a["parked"] or a["arrived"])]
    trajectories = {i: [actors[i]["position"]] for i in pending}
    with (folder / "result.json.frames.jsonl").open(encoding="utf-8") as handle:
        for line in handle:
            frame = json.loads(line)
            for i in pending:
                trajectories[i].append(frame[i]["position"])
    fig, axes = plt.subplots(1, 2, figsize=(12, 6))
    colors = dict(zip(pending, plt.cm.tab10(np.linspace(0, 1, len(pending)))))
    for axis in axes:
        for body in actors:
            if body["parked"] or body["arrived"]:
                center = np.asarray(body["position"]) + np.asarray(body["center_offset"])
                axis.add_patch(Circle(center[:2], body["radius"], facecolor="#87939f", alpha=.55))
        for i, points in trajectories.items():
            points = np.asarray(points)
            axis.plot(points[:, 0], points[:, 1], color=colors[i], linewidth=1.4)
            axis.scatter(*points[0, :2], color=colors[i], s=18, marker="o")
            goal = actors[i]["execution_goal"]
            axis.scatter(*goal[:2], color=colors[i], s=45, marker="*")
            axis.add_patch(Circle(goal[:2], actors[i]["arrival_subset"]["tolerance"],
                                  fill=False, edgecolor=colors[i], linewidth=.8))
        axis.set_aspect("equal")
        axis.set_xlabel("x (m)")
        axis.set_ylabel("y (m)")
        axis.grid(alpha=.15)
    axes[0].autoscale_view()
    axes[0].set_title("Traces natives des reprises")
    center = actors[actor]["position"]
    axes[1].set(xlim=(center[0]-zoom, center[0]+zoom), ylim=(center[1]-zoom, center[1]+zoom))
    axes[1].set_title(f"Départ de l'agent {actor}")
    fig.suptitle(f"Monde reconstruit : {audit['initial_terminal']} → {audit['final_terminal']} fins"
                 f" · {result['additional_steps']} pas de reprise + {len(result['hold_steps'])} pas d'arrêt")
    fig.legend(handles=[Line2D([], [], color="#87939f", marker="o", linestyle="", label="Corps garés conservés"),
                        Line2D([], [], color="#276aa0", label="Trajectoire exécutée"),
                        Line2D([], [], color="#276aa0", marker="*", linestyle="", label="Cible fine / rayon")],
               loc="lower center", bbox_to_anchor=(.5, .07), ncol=3, frameon=False)
    fig.text(.5, .025, f"Audit de toutes les paires : jeu minimal {audit['minimum_swept_clearance_m']*1000:.3f} mm"
             " · preuve conditionnelle, sans intégration ni échéance Studio qualifiée", ha="center", fontsize=9)
    fig.tight_layout(rect=(0, .14, 1, .94))
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=160)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--actor", type=int, required=True)
    parser.add_argument("--zoom", type=float, required=True)
    args = parser.parse_args()
    render(args.folder, args.output, args.actor, args.zoom)
