"""Render native continuation observations; never plan or infer successful arrivals."""

import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D
from matplotlib.patches import Circle
import numpy as np


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("campaign", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    rows = json.loads((args.campaign / "summary.json").read_text(encoding="utf-8"))
    observations = []
    original_seconds = set()
    for row in rows:
        case = args.campaign / row["case"]
        data = json.loads((case / "audit/native-timeline.json").read_text(encoding="utf-8"))
        scene = json.loads((case / "scene.json").read_text(encoding="utf-8"))
        reference = json.loads((case / "reference.json").read_text(encoding="utf-8"))
        original_seconds.add(round(reference["steps"] * reference["time_step_s"], 2))
        positions = np.asarray([[s["position"][:2] for s in frame] for frame in data["states"]])
        origin = (positions.min(axis=(0, 1)) + positions.max(axis=(0, 1))) / 2
        observations.append((row, scene, positions - origin))
    extent = max(float(np.abs(p).max()) for _, _, p in observations) * 1.1
    fig, axes = plt.subplots(1, len(rows), figsize=(5 * len(rows), 6), squeeze=False)
    fig.subplots_adjust(bottom=.23, top=.82, wspace=.25)
    for axis, (row, scene, positions) in zip(axes[0], observations):
        for i, actor in enumerate(scene["actors"]):
            path = positions[:, i]
            moving = bool(np.any(path != path[0]))
            axis.plot(*path.T, color="#147b86" if moving else "#b6bec3", lw=1, alpha=.8)
            axis.add_patch(Circle(path[-1], actor["profile"]["radius"],
                                  facecolor="#279470", edgecolor="#173d36", lw=.5))
            if moving:
                axis.scatter(*path[0], color="#cc8036", marker="x", s=20)
        audit = row["audit"]
        axis.set(title=f"{row['case']} · {row['arrivals']}/{audit['actors']}\n"
                       f"+{audit['continuation_seconds']:.2f} s · {row['steps']} pas",
                 xlim=(-extent, extent), ylim=(-extent, extent),
                 xlabel="X relatif (m)", ylabel="Y relatif (m)")
        axis.set_aspect("equal")
        axis.grid(alpha=.15)
    fig.suptitle("Guidance native expérimentale · trois continuations auditées", fontsize=16)
    fig.legend(handles=[
        Line2D([], [], color="#147b86", label="Trajectoire native"),
        Line2D([], [], color="#cc8036", marker="x", linestyle="", label="Départ de continuation"),
        Line2D([], [], color="#279470", marker="o", linestyle="", label="Fin au repos certifiée")],
        loc="lower center", bbox_to_anchor=(.5, .065), ncol=3, frameon=False)
    durations = "/".join(f"{s:g}" for s in sorted(original_seconds))
    limits = "/".join(str(s) for s in sorted({r["step_limit"] for r in rows}))
    fig.supxlabel(f"Échelles identiques, origine recentrée par scène · après {durations} s originales en échec\n"
                  f"Composition privée, non intégrée à Studio · plafonds supplémentaires : {limits} pas",
                  y=.015, fontsize=10)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(args.output, dpi=160, bbox_inches="tight", pad_inches=.2)
    plt.close(fig)


if __name__ == "__main__":
    main()
