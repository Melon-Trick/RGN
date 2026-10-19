"""Render native final observations with their actual clocks; no progress-gate inference."""

import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D
from matplotlib.patches import Circle
import numpy as np


def render(cases, output):
    observations = []
    extents = []
    for label, folder in cases:
        folder = Path(folder)
        scene = json.loads((folder / "scene.json").read_text(encoding="utf-8"))
        report = json.loads((folder / "report.json").read_text(encoding="utf-8"))
        actors = {actor["index"]: actor for actor in report["agents"]}
        expected = {i for i, actor in enumerate(scene["actors"]) if actor["enabled"]}
        if actors.keys() != expected:
            raise ValueError("complete native cohort required")
        for actor in actors.values():
            trail = np.asarray(actor["trail"])
            if trail.shape != (report["steps"] + 1, 3) or not np.isfinite(trail).all():
                raise ValueError("finite native XYZ samples required at every observed step")
            extents.extend((trail[:, :2].min(axis=0), trail[:, :2].max(axis=0)))
        observations.append((label, scene, report, actors))
    lower, upper = np.min(extents, axis=0), np.max(extents, axis=0)
    padding = max(float(np.max(upper - lower)) * .025, .001)
    figure, grid = plt.subplots(1, len(cases), figsize=(5 * len(cases), 3.6), squeeze=False)
    for axis, (label, scene, report, actors) in zip(grid[0], observations):
        for index, actor in actors.items():
            trail = np.asarray(actor["trail"])
            axis.plot(trail[:, 0], trail[:, 1], color="#9ba6af", lw=.6, alpha=.6)
            terminal = actor["terminal_observed"]
            axis.add_patch(Circle(trail[-1, :2], scene["actors"][index]["profile"]["radius"],
                                  facecolor="#167b83" if terminal else "#d07a26", lw=0))
        terminals = sum(actor["terminal_observed"] for actor in actors.values())
        arrivals = sum(actor["arrival_s"] is not None for actor in actors.values())
        axis.set(title=f"{label}\n{terminals}/{len(actors)} terminaux · {arrivals} événements"
                       f"\n{report['steps']} pas · {report['simulation_s']:.2f} s"
                       f"\nVerdict : {report['navigation']}",
                 xlabel="X (m)", ylabel="Y (m)",
                 xlim=(lower[0] - padding, upper[0] + padding),
                 ylim=(lower[1] - padding, upper[1] + padding))
        axis.title.set_fontsize(10)
        axis.set_aspect("equal")
        axis.grid(alpha=.15)
    figure.legend(handles=[
        Line2D([], [], color="#9ba6af", label="Trajectoire native"),
        Line2D([], [], color="#167b83", marker="o", linestyle="", label="Terminal au repos"),
        Line2D([], [], color="#d07a26", marker="o", linestyle="", label="Non terminal")],
        loc="lower center", bbox_to_anchor=(.5, .08), ncol=3, frameon=False)
    figure.supxlabel("Échelles spatiales communes · durées simulées propres à chaque observation\n"
                     "Observations finales ; aucune qualification de progression à horizon commun déduite",
                     y=.01, fontsize=9)
    figure.tight_layout(rect=(0, .17, 1, .90))
    output.parent.mkdir(parents=True, exist_ok=True)
    figure.savefig(output, dpi=150, bbox_inches="tight", pad_inches=.15)
    plt.close(figure)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--case", nargs=2, action="append", metavar=("LABEL", "DIRECTORY"), required=True)
    args = parser.parse_args()
    render(args.case, args.output)
