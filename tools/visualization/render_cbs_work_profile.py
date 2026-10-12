"""Render retained native work-charge attribution, never diagnostic runtime speed.

Input rows contain a native summary and source-location charge sites. Every site's
charge contributes exactly once to its preview's admitted work counter.
"""
import argparse
import json
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


CATEGORIES = ("Certificats", "Contraintes", "Cache relatif", "Bornes / sélection", "Autres")
COLORS = ("#377ca8", "#7567a6", "#c88322", "#718496", "#138b88")


def shares(row):
    total = row["profile"]["charges"]
    values = [0] * len(CATEGORIES)
    for site in row["profile"]["sites"]:
        source = site["file"].replace("\\", "/")
        owner = Path(source).name
        if ("/planning/coordination/contact_bands/" in "/" + source
                or owner in ("reservation_trajectory_index.h", "reservation_contact_band.h",
                             "reservation_conflict_cache.h")):
            category = 0
        elif (owner == "reservation_delay_bands.h"
              or "/motion/control/cbs/difference_bounds/" in "/" + source
              or "/motion/control/cbs/relative_bands/" in "/" + source):
            category = 1
        elif (owner == "reservation_relative_conflicts.h"
              or "/motion/control/cbs/relative_conflicts/" in "/" + source):
            category = 2
        elif (owner in ("reservation_cbs_relative_domain.h", "reservation_pair_cost_bounds.h")
              or any(f"/motion/control/cbs/{package}/" in "/" + source
                     for package in ("coupling_bounds", "pair_matching", "pairs", "domains",
                                     "search", "conflict_selection"))):
            category = 3
        else:
            category = 4
        values[category] += site["charges"]
    if total <= 0 or sum(values) != total:
        raise ValueError("source charges must exactly cover a positive native work counter")
    return [100 * value / total for value in values]


def label(row):
    return (row["name"].replace("catalog-", "").replace("volume-", "")
            .replace("False", "aller").replace("True", "retour")
            .replace("-order", "\nordre").replace("-transform", "\nrepère")
            .replace("-mixed", "\ncorps").replace("bounded_arrival", "borné").replace("-", " "))


def render(source, output, configuration=None, preview=False):
    rows = json.loads(source.read_text(encoding="utf-8"))
    values = np.asarray([shares(row) for row in rows])
    figure, axes = plt.subplots(2, 1, figsize=(13, 9), sharex=True,
                                gridspec_kw={"height_ratios": [2, 1]}, facecolor="#f4f7fa")
    x = np.arange(len(rows))
    base = np.zeros(len(rows))
    for index, (name, color) in enumerate(zip(CATEGORIES, COLORS)):
        axes[0].bar(x, values[:, index], bottom=base, color=color, label=name)
        base += values[:, index]
    axes[0].set(ylim=(0, 113), ylabel="Part des contrôles admis (%)")
    for index, row in enumerate(rows):
        axes[0].text(index, 103, f"{row['profile']['charges']:,}".replace(",", " "),
                     ha="center", fontsize=9)
    admissions = [row["summary"]["catalog"]["admitted_nodes"] for row in rows]
    axes[1].bar(x, admissions, color=["#138b88" if row["summary"]["navigation"] == "succeeded"
                                      else "#d3414f" for row in rows])
    for index, count in enumerate(admissions):
        axes[1].text(index, count + 12, str(count), ha="center", fontsize=10)
    axes[1].set(ylabel="États admis", ylim=(0, max(admissions) * 1.16),
                xticks=x, xticklabels=[label(row) for row in rows])
    for axis in axes:
        axis.spines[["top", "right"]].set_visible(False)
        axis.grid(axis="y", alpha=.18)
        axis.set_axisbelow(True)
    figure.suptitle("CBS · où passent les contrôles de travail", fontsize=19, y=.98)
    figure.text(.5, .94, configuration or "Charges natives observées",
                ha="center", fontsize=11)
    figure.legend(loc="lower center", ncol=3, frameon=False, bbox_to_anchor=(.5, .06))
    outcome = "aperçu admis" if preview else "arrivé"
    figure.text(.5, .018,
                f"Vert : {outcome} · rouge : refus au budget · charges exactes, aucun verdict de vitesse",
                ha="center", fontsize=10)
    figure.subplots_adjust(top=.89, bottom=.19, left=.09, right=.98, hspace=.2)
    figure.savefig(output, dpi=140, facecolor=figure.get_facecolor())
    plt.close(figure)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--configuration", help="Actual platform, build and measured scope")
    parser.add_argument("--preview", action="store_true", help="No physical execution in these reports")
    args = parser.parse_args()
    render(args.source, args.output, args.configuration, args.preview)


if __name__ == "__main__":
    main()
