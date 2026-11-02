"""Render measured native approach/arrival counts, without reconstructing trajectories."""

import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


def render(qualification: Path, output: Path) -> None:
    data = json.loads(qualification.read_text(encoding="utf-8"))
    panels = []
    for platform in ("windows", "linux"):
        rows = [row for row in data[platform]["cases"] if row[2] == "0"]
        if len(rows) != 6 or any(row[7] != "1" for row in rows):
            raise ValueError("Expected six completed native approach/arrival journeys")
        panels.append((platform, rows))
    maximum = max(int(row[4]) + int(row[5]) + int(row[6])
                  for _, rows in panels for row in rows)
    fig, axes = plt.subplots(1, 2, figsize=(11, 4.4), sharey=True)
    fig.subplots_adjust(top=.76, bottom=.27, wspace=.12)
    for axis, (platform, rows) in zip(axes, panels):
        tracking = [int(row[4]) for row in rows]
        stopping = [int(row[5]) for row in rows]
        arrival = [int(row[6]) for row in rows]
        if any(stopping):
            raise ValueError("This figure expects direct approaches without intermediate stops")
        labels = [f"{row[0]} · {'X+' if row[1] == '0' else 'Y−'}" for row in rows]
        axis.bar(labels, tracking, color="#167d8d", label="Suivi physique")
        axis.bar(labels, arrival, bottom=tracking, color="#dd9b3e", label="Arrivée certifiée")
        for index, (first, last) in enumerate(zip(tracking, arrival)):
            axis.text(index, first + last + 2, str(first + last), ha="center", fontsize=9)
        axis.set(title=platform.capitalize(), xlabel="Échelle · orientation",
                 ylim=(0, maximum * 1.17))
        axis.set_axisbelow(True)
        axis.grid(axis="y", alpha=.2)
    axes[0].set_ylabel("Pas physiques réellement appliqués")
    fig.suptitle("Approche puis arrivée physique via Service", y=.97, fontsize=16)
    fig.legend(*axes[0].get_legend_handles_labels(), loc="upper center",
               bbox_to_anchor=(.5, .9), ncol=2, frameon=False)
    fig.text(.5, .08, "Un agent · région réservée exclusivement · comptes des sorties natives\n"
             "Service encore followingPath : acquittement logique et parking non qualifiés.",
             ha="center", fontsize=9)
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=150)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("qualification", type=Path)
    parser.add_argument("output", type=Path)
    arguments = parser.parse_args()
    render(arguments.qualification, arguments.output)
