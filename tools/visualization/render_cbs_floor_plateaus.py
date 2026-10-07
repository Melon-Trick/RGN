"""Render paid child-floor observations; no CPU or cardinality verdict."""
import argparse
import json
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


def render(records, output):
    labels = [row["name"].replace("catalog-", "").replace("-volume-False", " aller")
              .replace("-volume-True", " retour").replace("-order", " ordre")
              .replace("-transform", " repère") for row in records]
    positions = np.arange(len(records))
    same = np.array([row["equal_parent_floor_children"] for row in records])
    raised = np.array([row["raised_parent_floor_children"] for row in records])
    assert np.all(same + raised == [row["successfully_prepared_children"] for row in records])
    figure, axes = plt.subplots(2, 1, figsize=(12, 8), facecolor="#f4f7fa")
    upper, lower = axes
    upper.bar(positions, same, color="#d2a253", label="Même borne que le parent")
    upper.bar(positions, raised, bottom=same, color="#247b99", label="Borne plus haute")
    upper.set(ylabel="Enfants préparés", ylim=(0, max(same + raised) * 1.23))
    for x, count in zip(positions, same + raised):
        upper.text(x, count + 12, str(count), ha="center")
    upper.legend(loc="upper right", frameon=False)
    totals = np.array([row["complete_two_child_groups"] for row in records])
    assert np.all(totals > 0)
    bottom = np.zeros(len(records))
    colors = ("#a0acb7", "#d2a253", "#247b99")
    for count, color in enumerate(colors):
        values = np.array([row["two_child_raised_patterns"].get(str(count), 0)
                           for row in records]) * 100 / totals
        lower.bar(positions, values, bottom=bottom, color=color,
                  label=f"{count} borne{'s' if count != 1 else ''} plus haute{'s' if count != 1 else ''}")
        bottom += values
    assert np.allclose(bottom, 100)
    for x, count in zip(positions, totals):
        lower.text(x, 104, f"{count} groupes", ha="center", fontsize=10)
    lower.set(ylabel="Groupes à deux enfants (%)", ylim=(0, 118), yticks=(0, 25, 50, 75, 100))
    lower.legend(ncol=3, loc="upper center", bbox_to_anchor=(.5, -.17), frameon=False)
    for axis in axes:
        axis.set(xticks=positions, xticklabels=labels)
        axis.grid(axis="y", alpha=.18)
        axis.set_axisbelow(True)
    figure.suptitle("CBS exact · bornes des enfants déjà préparés", fontsize=17, y=.97)
    figure.text(.5, .922, "Linux · Clang 22 Release · six replays identiques hors temps", ha="center")
    figure.text(.5, .025, "Seule la partition choisie est observée ; absences et interruptions restent non classées.",
                ha="center", fontsize=10)
    figure.subplots_adjust(top=.87, bottom=.19, left=.1, right=.97, hspace=.46)
    figure.savefig(output, dpi=140, facecolor=figure.get_facecolor())
    plt.close(figure)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    render(json.loads(args.source.read_text(encoding="utf-8")), args.output)
