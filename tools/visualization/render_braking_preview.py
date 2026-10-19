"""Plot observed native isolated rollouts; never reconstruct controller movement."""
import argparse
import json
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D
from matplotlib.patches import Circle
import numpy as np


def render(source, output):
    data = json.loads(source.read_text(encoding="utf-8"))
    cases = data["cases"]
    if not cases:
        raise ValueError("Native observations are required")
    observations = []
    for case in cases:
        before, after = case["before"], case["after"]
        if before["actor"] != after["actor"] or before["route_points"] != after["route_points"]:
            raise ValueError("Compare the same actor and native route")
        if before["schedule_status"] == 0 or after["schedule_status"] != 0:
            raise ValueError("Require an original refusal and a complete candidate schedule")
        if after["states"][-1]["velocity"] != [0, 0, 0] or after["states"][-1]["acceleration"] != [0, 0, 0]:
            raise ValueError("The observed candidate must end at exact rest")
        paths = [np.asarray([s["position"][:2] for s in row["states"]])
                 for row in (before, after)]
        points = np.concatenate(paths)
        origin = (points.min(axis=0) + points.max(axis=0)) / 2
        observations.append((case, paths, origin))
    extent = max(float(np.abs(path - origin).max())
                 for _, paths, origin in observations for path in paths) + .7
    figure, axes = plt.subplots(1, len(cases), figsize=(5 * len(cases), 6), squeeze=False)
    for axis, (case, paths, origin) in zip(axes[0], observations):
        before, after = case["before"], case["after"]
        mover = before["mover_before"]
        for body in case["fixed"]:
            center = np.asarray(body["position"][:2]) + np.asarray(body["center_offset"][:2])
            center -= np.asarray(mover["center_offset"][:2]) + origin
            axis.add_patch(Circle(center, body["radius"] + mover["radius"],
                                  facecolor="#e3e7eb", edgecolor="#a2abb3", lw=.6))
        route = np.asarray(before["route_points"])[:, :2] - origin
        axis.plot(*route.T, color="#a0a4a8", lw=1, ls=":")
        for path, color, style in zip(paths, ("#ce792b", "#127b8b"), ("--", "-")):
            axis.plot(*(path - origin).T, color=color, lw=2, ls=style)
        axis.scatter(*(paths[0][-1] - origin), color="#b82738", marker="x", s=55)
        axis.scatter(*(paths[1][0] - origin), color="#127b8b", marker="o", s=25)
        axis.scatter(*(paths[1][-1] - origin), color="#197446", marker="*", s=70)
        subset = mover["arrival_subset"]
        goal = np.asarray(mover["execution_goal"][:2]) - origin
        axis.add_patch(Circle(goal, subset["tolerance"], fill=False,
                              edgecolor="#197446", lw=1.5))
        axis.set(title=f"{case['label']} · horizon {case['prediction_steps']} pas\n"
                       f"Refus : {before['schedule_steps']} · Repos : {after['schedule_steps']}",
                 xlim=(-extent, extent), ylim=(-extent, extent),
                 xlabel="X relatif (m)", ylabel="Y relatif (m)")
        axis.set_aspect("equal", adjustable="box")
        axis.grid(alpha=.15)
    figure.suptitle(data.get("title", "Suivis natifs isolés · prévision de freinage bornée"), fontsize=15)
    figure.legend(handles=[
        Line2D([], [], color="#ce792b", ls="--", label="Suivi initial"),
        Line2D([], [], color="#127b8b", label=data.get("candidate_label", "Suivi avec prévision bornée")),
        Line2D([], [], color="#b82738", marker="x", ls="", label="Commande refusée"),
        Line2D([], [], color="#197446", marker="*", ls="", label="Repos dans la région")],
        loc="lower center", bbox_to_anchor=(.5, .14), ncol=2, frameon=False)
    figure.text(.5, .09, "Mêmes routes, corps, profils et limites · axes à la même échelle",
                ha="center", fontsize=9)
    figure.text(.5, .025,
                "Gris : sphères fixes dilatées, sans réserves numériques · points : route proposée\n"
                "Autres agents mobiles exclus · aucun rejeu collectif ou propriétaire Studio qualifié",
                ha="center", fontsize=9)
    figure.subplots_adjust(top=.83, bottom=.29, left=.05, right=.98, wspace=.26)
    output.parent.mkdir(parents=True, exist_ok=True)
    figure.savefig(output, dpi=150)
    plt.close(figure)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    render(args.source, args.output)
