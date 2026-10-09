"""Render exclusive native CBS phase charges from retained diagnostic output."""
import argparse
import json
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


def render(source, output, configuration):
    rows = json.loads(source.read_text(encoding="utf-8"))
    if not rows:
        raise ValueError("No phase measurements")
    for row in rows:
        if (sum(row["measured"]["work"]) != row["candidate"]["catalog"]["expansions"]
                or len(row["measured"]["expansions"]) != row["summary"]["popped"]):
            raise ValueError("Phase ledger does not reconcile with native work")
    values = np.asarray([row["measured"]["work"] for row in rows])
    figure, axis = plt.subplots(figsize=(11, 6), facecolor="#f4f7fa")
    x = np.arange(len(rows)); base = np.zeros(len(rows))
    categories = ("Autres", "Racine", "Bornes", "Conflits", "Branches", "Rétention")
    colors = ("#a6bac5", "#cab97e", "#377ca8", "#d49230", "#7567a6", "#588775")
    for index, (name, color) in enumerate(zip(categories, colors)):
        axis.bar(x, values[:, index], bottom=base, color=color, label=name, width=.6)
        base += values[:, index]
    largest = max(base)
    for index, row in enumerate(rows):
        summary = row["summary"]
        axis.text(index, base[index] + largest*.025,
                  f"{summary['popped']} retirés\n{summary['complete_without_child']} sans enfant",
                  ha="center", fontsize=10)
    labels = [row["name"].replace("catalog-24-volume-True", "standard")
              .replace("-mixed", " · gabarits").replace("-order", " · ordre")
              .replace("-transform", " · repère") + "\n" + row["mode"].upper()
              for row in rows]
    axis.set(ylim=(0, largest*1.17), ylabel="Contrôles natifs", xticks=x, xticklabels=labels)
    axis.ticklabel_format(axis="y", style="plain")
    axis.grid(axis="y", alpha=.18); axis.set_axisbelow(True)
    axis.spines[["top", "right"]].set_visible(False)
    figure.suptitle("CBS · répartition du travail accepté", fontsize=18, y=.96)
    figure.text(.5, .90, configuration + " · quotas conservés", ha="center", fontsize=10)
    figure.legend(loc="lower center", ncol=6, frameon=False, bbox_to_anchor=(.5, .06))
    figure.text(.5, .025,
                "Phases exclusives · sans enfant : expansion complète hors but · autres : prévalidation et travail restant",
                ha="center", fontsize=9)
    figure.subplots_adjust(top=.83, bottom=.21, left=.10, right=.97)
    figure.savefig(output, dpi=140, facecolor=figure.get_facecolor()); plt.close(figure)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--configuration", required=True)
    args = parser.parse_args()
    render(args.source, args.output, args.configuration)
