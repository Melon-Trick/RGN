"""Compare two explicit prediction policies from native Studio reports, without simulation."""

import argparse
import copy
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D
from matplotlib.ticker import MaxNLocator
from mpl_toolkits.mplot3d.art3d import Poly3DCollection
import numpy as np


def render(tracking, braking, output, configuration):
    reports = [json.loads(path.read_text(encoding="utf-8")) for path in (tracking, braking)]
    scenes = []
    for mode, report in enumerate(reports):
        scene = copy.deepcopy(report["scene"])
        if len(scene["actors"]) != 1 or len(report["agents"]) != 1:
            raise ValueError("This comparison requires one ordinary actor per native report")
        if scene["actors"][0]["controller"].pop("predictionMode") != mode:
            raise ValueError("The recorded native prediction identity differs from the label")
        if report["navigation"] != "succeeded" or report["agents"][0]["first_failure"]:
            raise ValueError("Both native rollouts must complete without a body/support failure")
        scenes.append(scene)
    if scenes[0] != scenes[1] or reports[0]["source_geometry"] != reports[1]["source_geometry"]:
        raise ValueError("Only the explicit prediction policy may differ")
    labels = ("Suivi réactif · mode 0", "Freinage fini · mode 1")
    colors = ("#b86b18", "#007e94")
    trails = [np.asarray(report["agents"][0]["trail"]) for report in reports]
    if any(len(trail) != report["steps"] + 1 for trail, report in zip(trails, reports)):
        raise ValueError("Require an untruncated native trail, one point per simulated step")
    geometry = np.asarray(reports[0]["source_geometry"])
    fig = plt.figure(figsize=(12, 8), facecolor="#f4f7fb")
    axis = fig.add_axes((.04, .28, .68, .62), projection="3d")
    axis.add_collection3d(Poly3DCollection(geometry, facecolor="#b4bdc6", edgecolor="#8191a0",
                                         alpha=.13, linewidth=.2))
    axis.set_facecolor(fig.get_facecolor())
    for i, (trail, label, color) in enumerate(zip(trails, labels, colors)):
        axis.plot(*trail.T, color=color, label=label, linewidth=3 if i == 0 else 1.7,
                  linestyle="--" if i == 0 else "-")
        axis.scatter(*trail[0], color=color, marker="o", s=25)
        axis.scatter(*trail[-1], color=color, marker="*", s=75)
    low, high = geometry.min(axis=(0, 1)), geometry.max(axis=(0, 1))
    axis.set(xlim=(low[0], high[0]), ylim=(low[1], high[1]), zlim=(low[2], high[2]),
             xlabel="X (m)", ylabel="Y (m)", zlabel="Z (m)")
    axis.set_box_aspect(np.maximum(high - low, .1))
    for dimension in (axis.xaxis, axis.yaxis, axis.zaxis):
        dimension.set_major_locator(MaxNLocator(nbins=3))
    axis.view_init(elev=24, azim=-35)
    fig.suptitle("Prévision ordinaire · deux choix explicites", fontsize=19)
    for i, (report, label, color) in enumerate(zip(reports, labels, colors)):
        agent = report["agents"][0]
        text = (f"{label}\n{report['steps']} pas · arrivée {agent['arrival_s']:.3f} s\n"
                f"v max {agent['maximum_speed_m_s']:.3f} m/s\n"
                f"a max {agent['maximum_acceleration_m_s2']:.3f} m/s²\n"
                f"jerk max {agent['maximum_jerk_m_s3']:.3f} m/s³")
        fig.text(.70, .76 - i * .28, text, color=color, fontsize=11, va="top")
    handles = [Line2D([], [], color=color, label=label) for color, label in zip(colors, labels)]
    handles += [Line2D([], [], color="#8191a0", label="Géométrie native"),
                Line2D([], [], color="#203246", marker="o", linestyle="", label="Départ"),
                Line2D([], [], color="#203246", marker="*", linestyle="", label="Fin observée")]
    fig.legend(handles=handles, loc="lower center", bbox_to_anchor=(.5, .14), ncol=3)
    horizon = reports[0]["scene"]["actors"][0]["controller"]["maximumPredictionSteps"]
    fig.text(.06, .06, f"{configuration} · horizon {horizon} inchangé · mêmes scène et réglages\n"
             "Traces et mesures natives ; physique hôte non simulée. Aucun sélecteur automatique qualifié.",
             fontsize=10, color="#203246")
    fig.savefig(output, dpi=150, facecolor=fig.get_facecolor())
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tracking", type=Path)
    parser.add_argument("braking", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--configuration", required=True)
    args = parser.parse_args()
    render(args.tracking, args.braking, args.output, args.configuration)
