"""Render route arbitration and executed positions from the native regression CSV."""

import argparse
import csv
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.lines import Line2D
from matplotlib.patches import Patch, Rectangle


def render(source: Path, output: Path) -> None:
    with source.open(encoding="utf-8") as stream:
        rows = list(csv.DictReader(stream))
    fig, axes = plt.subplots(1, 2, figsize=(14, 6), facecolor="#f4f7fa")
    for direction, ax in enumerate(axes):
        selected = [row for row in rows if int(row["reverse"]) == direction]
        phases = {}
        for phase in ("before", "after", "executed", "traffic"):
            phases[phase] = np.asarray(
                [[float(row[key]) for key in ("x", "y", "z")]
                 for row in selected if row["phase"] == phase]
            )
            if len(phases[phase]) < 2 or not np.all(np.isfinite(phases[phase])):
                raise ValueError(f"Missing finite native data: {direction}/{phase}")
        lower, upper = phases["traffic"]
        ax.add_patch(Rectangle(lower[:2], *(upper - lower)[:2],
                               facecolor="#f29f54", alpha=.25))
        for phase, color, style, width in (
            ("before", "#728294", "--", 1.5),
            ("after", "#069caa", "-", 3),
            ("executed", "#bd2775", "-", 1.5),
        ):
            data = phases[phase]
            ax.plot(data[:, 0], data[:, 1], color=color, ls=style, lw=width)
        data = phases["executed"]
        ax.scatter(*data[0, :2], color="#193449", s=45, zorder=4)
        ax.scatter(*data[-1, :2], color="#193449", marker="*", s=110, zorder=4)
        first = next(row for row in selected if row["phase"] == "before")
        name = "Aller" if direction == 0 else "Retour"
        ax.set(title=f"{name} · score {float(first['current_seconds']):.2f} → "
                     f"{float(first['candidate_seconds']):.2f} s",
               xlabel="X (m)", ylabel="Y (m)", xlim=(-10, 10), ylim=(-4, 4))
        ax.set_aspect("equal")
        ax.grid(alpha=.15)
    fig.suptitle("Trafic · changement de route et arrivée physique", fontsize=18)
    fig.legend(handles=[
        Patch(color="#f29f54", alpha=.4, label="Orange : zone coûteuse"),
        Line2D([], [], color="#728294", ls="--", label="Tirets : route initiale"),
        Line2D([], [], color="#069caa", lw=3, label="Cyan : route retenue"),
        Line2D([], [], color="#bd2775", label="Rose : positions exécutées"),
        Line2D([], [], color="#193449", marker="o", ls="", label="Rond : départ"),
        Line2D([], [], color="#193449", marker="*", ls="", label="Étoile : arrivée"),
    ], loc="lower center", ncol=3, frameon=False)
    fig.text(.5, .16, "Score = durée prévue + pénalité de trafic / vitesse maximale",
             ha="center", color="#526579")
    fig.subplots_adjust(top=.88, bottom=.23, left=.06, right=.98, wspace=.16)
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=150)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    arguments = parser.parse_args()
    render(arguments.source, arguments.output)
