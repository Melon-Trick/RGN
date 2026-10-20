"""Render retained native preparation/replay outputs without simulating movement."""

import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D
import numpy as np


def render(campaign, output):
    qualification = json.loads((campaign / "qualification.json").read_text(encoding="utf-8"))
    if not qualification["passed"]:
        raise ValueError("Require a qualified same-platform native replay")
    observations = []
    for case in qualification["cases"]:
        name = case["case"]
        prepared = json.loads((campaign / (name + ".json")).read_text(encoding="utf-8"))["results"]
        ordinary = json.loads((campaign / (name + "-ordinary-0.json")).read_text(encoding="utf-8"))["results"]
        for row in prepared:
            if row["selected_mode"] == 0:
                continue
            old = next(item for item in ordinary if item["actor"] == row["actor"])
            if row["schedule_status"] != 0 or old["schedule_status"] == 0:
                raise ValueError("Require an actual refused-first-mode / completed-preparation pair")
            paths = [np.array([state["position"][:2] for state in item["states"]]) for item in (old, row)]
            observations.append((name, row, old, paths))
    if not observations:
        raise ValueError("No changed native policy to display")
    extent = max(float(np.ptp(np.concatenate(paths), axis=0).max()) for _, _, _, paths in observations) * 1.15
    fig, axes = plt.subplots(1, len(observations), figsize=(5 * len(observations), 5.6), squeeze=False)
    fig.subplots_adjust(top=.78, bottom=.28, wspace=.3)
    for axis, (name, row, old, paths) in zip(axes[0], observations):
        origin = (np.concatenate(paths).min(axis=0) + np.concatenate(paths).max(axis=0)) / 2
        for path, color, style in zip(paths, ("#b46924", "#087f8c"), ("--", "-")):
            axis.plot(*(path - origin).T, color=color, linestyle=style, linewidth=2)
        axis.scatter(*(paths[0][-1] - origin), marker="x", color="#b46924", s=45)
        axis.scatter(*(paths[1][-1] - origin), marker="*", color="#087f8c", s=65)
        diag = row["preparation"]
        axis.set(title=f"{name} · acteur {row['actor']}\n"
                       f"{old['schedule_steps']} pas avant refus → {row['schedule_steps']} pas complets",
                 xlim=(-extent / 2, extent / 2), ylim=(-extent / 2, extent / 2),
                 xlabel="X relatif (m)", ylabel="Y relatif (m)")
        axis.set_aspect("equal")
        axis.grid(alpha=.15)
        axis.text(.5, -.21, f"{diag['attempts']} essais · {diag['physical_steps']}/{row['schedule_maximum_steps']} pas cumulés",
                  transform=axis.transAxes, ha="center", fontsize=9)
    fig.suptitle(f"Préparation native · {len(observations)} prévisions auparavant refusées", fontsize=16)
    fig.legend(handles=[Line2D([], [], color="#b46924", linestyle="--", marker="x", label="Suivi seul, refus"),
                        Line2D([], [], color="#087f8c", marker="*", label="Freinage sélectionné, fin de prévision")],
               loc="lower center", bbox_to_anchor=(.5, .055), ncol=2, frameon=False)
    fig.text(.5, .025, "Windows x86_64 Release · ordre autorisé 0 puis 1 · mêmes plafonds · échelles identiques\n"
             "États natifs après capture des corps immobiles ; aucun certificat collectif ni physique hôte.",
             ha="center", fontsize=9)
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=150, bbox_inches="tight")
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("campaign", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    render(args.campaign, args.output)
