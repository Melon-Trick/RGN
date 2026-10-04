"""Render retained bound charges for popped and still-queued CBS nodes.

Read native diagnostic rows only. The ledger must cover the original work
counter exactly; queued charges are an opportunity, never a predicted saving.
"""
import argparse
import json
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


def ledger(row):
    value = row["measured"]
    if (value["total_charges"] != row["candidate"]["catalog"]["expansions"]
            or value["admitted_charges"] != value["popped_charges"] + value["queued_charges"]
            or value["bound_charges"] != value["admitted_charges"]
               + value["duplicate_charges"] + value["incomplete_charges"]):
        raise ValueError("Bound ledger must cover the original native charges")
    values = (value["popped_charges"], value["queued_charges"],
              value["duplicate_charges"] + value["incomplete_charges"],
              value["total_charges"] - value["bound_charges"])
    if any(part < 0 for part in values):
        raise ValueError("Negative bound charge bucket")
    return values


def render(source, output, configuration):
    rows = json.loads(source.read_text(encoding="utf-8"))
    if not rows:
        raise ValueError("No measured CBS rows")
    values = np.asarray([ledger(row) for row in rows])
    figure, axis = plt.subplots(figsize=(11, 6), facecolor="#f4f7fa")
    x = np.arange(len(rows)); base = np.zeros(len(rows))
    categories = ("Bornes retirées", "Bornes en file", "Bornes écartées", "Autres contrôles")
    for index, (name, color) in enumerate(zip(categories, ("#377ca8", "#d49230", "#7567a6", "#a6bac5"))):
        axis.bar(x, values[:, index], bottom=base, color=color, label=name, width=.6)
        base += values[:, index]
    largest = max(row["measured"]["total_charges"] for row in rows)
    for index, row in enumerate(rows):
        value = row["measured"]
        annotation = (f"{value['queued_charges']:,} en file\n"
                      f"{100 * value['queued_charges'] / value['total_charges']:.2f} % du total")
        axis.text(index, value["total_charges"] + largest * .035,
                  annotation.replace(",", " "), ha="center", fontsize=10)
    labels = [row["name"].replace("catalog-", "").replace("volume-", "")
              .replace("False", "aller").replace("True", "retour").replace("-", " · ")
              for row in rows]
    axis.set(ylim=(0, largest * 1.19), ylabel="Contrôles natifs", xticks=x, xticklabels=labels)
    axis.ticklabel_format(axis="y", style="plain")
    axis.grid(axis="y", alpha=.18); axis.set_axisbelow(True)
    axis.spines[["top", "right"]].set_visible(False)
    figure.suptitle("CBS · coût des bornes déjà calculées", fontsize=18, y=.96)
    figure.text(.5, .90, f"{configuration} · {len(rows)} originaux · quotas conservés",
                ha="center", fontsize=10)
    figure.legend(loc="lower center", ncol=4, frameon=False, bbox_to_anchor=(.5, .06))
    figure.text(.5, .025, "En file : nœuds jamais retirés · les bornes et autres contrôles couvrent le total · aucun gain prédit",
                ha="center", fontsize=10)
    figure.subplots_adjust(top=.83, bottom=.20, left=.10, right=.97)
    figure.savefig(output, dpi=140, facecolor=figure.get_facecolor()); plt.close(figure)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--configuration", required=True, help="Actual measured compiler/platform/backend")
    args = parser.parse_args(); render(args.source, args.output, args.configuration)


if __name__ == "__main__":
    main()
