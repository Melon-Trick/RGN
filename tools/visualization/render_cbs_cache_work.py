"""Render exclusive cache-service work from the retained native phase observer."""
import argparse
import json
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


def render(source, output, configuration):
    rows = json.loads(source.read_text(encoding="utf-8"))
    for row in rows:
        value = row["measured"]
        if ([sum(p) for p in value["service_work"]] != value["work"]
                or sum(value["work"]) != row["candidate"]["catalog"]["expansions"]):
            raise ValueError("Service accounting does not reconcile with native work")
    values = np.asarray([r["measured"]["service_work"] for r in rows])
    labels = [r["name"].replace("catalog-24-volume-True", "standard")
              .replace("-mixed", " · gabarits").replace("-order", " · ordre")
              .replace("-transform", " · repère") + "\n" + r["mode"].upper() for r in rows]
    names = ("Autres services", "Cache relatif : hit", "Témoin relatif",
             "Enrichissement", "Accès contact", "Géométrie après miss")
    colors = ("#a6bac5", "#6ab49d", "#d9b274", "#9478b6", "#d47457", "#347faa")
    figure, axes = plt.subplots(1, 3, figsize=(17, 6), sharey=True, facecolor="#f4f7fa")
    upper = max(values[:, p, :].sum(axis=1).max() for p in (2, 3, 4)) * 1.1
    for axis, phase, title in zip(axes, (2, 3, 4), ("Bornes", "Conflits", "Branches")):
        base = np.zeros(len(rows)); x = np.arange(len(rows))
        for index, (name, color) in enumerate(zip(names, colors)):
            axis.bar(x, values[:, phase, index], bottom=base, color=color, label=name, width=.65)
            base += values[:, phase, index]
        axis.set(title=title, ylim=(0, upper), xticks=x, xticklabels=labels)
        axis.ticklabel_format(axis="y", style="plain")
        axis.tick_params(axis="x", labelsize=8)
        axis.grid(axis="y", alpha=.18); axis.set_axisbelow(True)
        axis.spines[["top", "right"]].set_visible(False)
    axes[0].set_ylabel("Contrôles natifs acceptés")
    figure.suptitle("CBS · caches et géométrie par phase", fontsize=18, y=.96)
    figure.text(.5, .90, configuration + " · quotas originaux", ha="center", fontsize=10)
    handles, legends = axes[0].get_legend_handles_labels()
    figure.legend(handles, legends, loc="lower center", ncol=3, frameon=False,
                  bbox_to_anchor=(.5, .045))
    figure.text(.5, .02, "Services exclusifs · axes identiques · miss : résultat absent du cache",
                ha="center", fontsize=9)
    figure.subplots_adjust(top=.82, bottom=.22, left=.07, right=.98, wspace=.08)
    figure.savefig(output, dpi=140, facecolor=figure.get_facecolor()); plt.close(figure)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--configuration", required=True)
    args = parser.parse_args()
    render(args.source, args.output, args.configuration)
