"""Render complete native cohort forecasts and the retained initial-margin refusal."""
import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D
from matplotlib.patches import Circle
import numpy as np


def render(campaign, output, context):
    proof = json.loads((campaign / "qualification.json").read_text(encoding="utf-8"))
    if not proof["passed"] or type(proof.get("native_object_substitution")) is not bool:
        raise ValueError("Require completed native observations and explicit SDK provenance")
    refused = json.loads((campaign / "requested.json").read_text(encoding="utf-8"))
    complete = json.loads((campaign / "exact-host.json").read_text(encoding="utf-8"))
    public = proof.get("public_owned_api", False)
    initial_refusal = (refused["status"] == 1 and refused["orders"] == 0
                       and refused["physical_steps"] == 0 and refused["certificate_checks"] > 0
                       if public else refused["initial_certificate"] != 0)
    if complete["status"] != 0 or not initial_refusal or refused["rows"]:
        raise ValueError("Require complete forecasts and a separately retained initial refusal")
    if complete["observations"] != refused["observations"] or complete["fixed"] != refused["fixed"]:
        raise ValueError("Require identical native physical observations")
    if complete["tracking_margin"] != 0 or refused["tracking_margin"] <= 0:
        raise ValueError("Require explicitly different margins; never infer a fallback")
    observations = {row["actor"]: row for row in complete["observations"]}
    if set(observations) != {row["actor"] for row in complete["rows"]}:
        raise ValueError("Refuse partial cohort output")
    paths = {row["actor"]: np.asarray([p["position"][:2] for p in row["occupation" if public else "points"]])
             for row in complete["rows"]}
    positions = np.asarray([row["center"][:2] for row in complete["fixed"]]
                           + [row["center"][:2] for row in observations.values()])
    points = np.concatenate([positions, *paths.values()])
    if not np.isfinite(points).all():
        raise ValueError("Require finite native positions")
    low, high = points.min(axis=0), points.max(axis=0)
    pad = float((high - low).max()) * .08
    colors = {identity: plt.get_cmap("tab10")(index % 10)
              for index, identity in enumerate(complete["order"])}
    fig, axes = plt.subplots(1, 2, figsize=(12, 4.2))
    fig.subplots_adjust(top=.83, bottom=.32, wspace=.23)
    for axis, report in zip(axes, (refused, complete)):
        for fixed in complete["fixed"]:
            axis.add_patch(Circle(fixed["center"][:2], fixed["radius"],
                                  facecolor="#aeb6bd", edgecolor="#6f7880", alpha=.55))
        for identity, row in observations.items():
            axis.add_patch(Circle(row["center"][:2], row["radius"] + report["tracking_margin"],
                                  fill=False, color=colors[identity], linewidth=1.6))
        axis.set(xlim=(low[0] - pad, high[0] + pad), ylim=(low[1] - pad, high[1] + pad),
                 xlabel="X · projection du monde", ylabel="Y · projection du monde")
        axis.set_aspect("equal")
        axis.grid(alpha=.15)
    axes[0].set_title(f"Marge {refused['tracking_margin']:g} · refus initial conservé", fontsize=11)
    axes[1].set_title(f"Marge 0 explicite · {len(paths)} prévisions complètes", fontsize=11)
    for identity, path in paths.items():
        axes[1].plot(*path.T, color=colors[identity], linewidth=1.8)
        axes[1].scatter(*path[-1], color=colors[identity], marker="*", s=70, zorder=4)
    label = "possédée / API publique" if public else "privée"
    fig.suptitle(f"Préparation collective {label} · observations natives", fontsize=15)
    handles = [Line2D([], [], color=colors[i], label=f"Agent {i}") for i in complete["order"]]
    handles.append(Line2D([], [], color="#7b858c", marker="o", linestyle="", label="Corps garés"))
    fig.legend(handles=handles, loc="lower center", bbox_to_anchor=(.5, .12),
               ncol=len(handles), frameon=False)
    sdk = "composition préliminaire" if proof["native_object_substitution"] else "SDK intégré"
    fig.text(.5, .035, f"{context} · {sdk} · axes identiques\n"
             f"{complete['total_physical_steps']} / {complete['maximum_physical_steps']} crédits cumulés · "
             "cercles : occupations ; lignes : prévisions ; étoiles : fins prévues\n"
             "Diagnostic cinématique exact seulement · aucun mouvement Studio publié",
             ha="center", fontsize=9)
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=145, bbox_inches="tight")
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("campaign", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--context", required=True, help="Actual platform and build")
    args = parser.parse_args()
    render(args.campaign, args.output, args.context)
