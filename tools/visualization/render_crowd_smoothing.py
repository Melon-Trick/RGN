"""Compare measured completion and retained forecast memory across crowd smoothing modes."""
import argparse
import json
import statistics
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    rows = json.loads(args.input.read_text(encoding="utf-8"))
    platforms = sorted({row["platform"] for row in rows}, reverse=True)
    modes = sorted({row["mode"] for row in rows})
    groups = sorted({(row["agents"], row["dynamics"]) for row in rows})
    names = {row["mode"]: row["mode_name"] for row in rows}
    labels = {"original": "origine", "slower": "lent", "faster": "rapide"}
    fig, axes = plt.subplots(2, len(platforms), figsize=(14, 8), squeeze=False,
                             sharey="row", constrained_layout=True)
    colors = plt.get_cmap("tab10").colors
    width = 1 / (len(modes) + 1)
    for column, platform in enumerate(platforms):
        for index, mode in enumerate(modes):
            cohorts = [[row for row in rows if row["platform"] == platform
                        and row["mode"] == mode
                        and (row["agents"], row["dynamics"]) == group] for group in groups]
            if any(not cohort for cohort in cohorts):
                raise ValueError("incomplete mode/platform cohort")
            x = np.arange(len(groups)) + (index - (len(modes) - 1) / 2) * width
            for axis, field, factor in ((axes[0, column], "simulation_s", 1),
                                         (axes[1, column], "peak_retained_bytes", 1 / 1024)):
                values = [[row[field] * factor for row in cohort] for cohort in cohorts]
                medians = np.array([statistics.median(value) for value in values])
                ranges = np.array([[medians[i] - min(value) for i, value in enumerate(values)],
                                   [max(value) - medians[i] for i, value in enumerate(values)]])
                axis.bar(x, medians, width=width, yerr=ranges, capsize=2,
                         color=colors[index % len(colors)], label=names[mode])
        for axis in axes[:, column]:
            axis.set_xticks(range(len(groups)), [f"{n} · {labels.get(d, d)}" for n, d in groups])
            axis.set_ylim(bottom=0)
            axis.grid(axis="y", alpha=.2)
        axes[0, column].set_title(platform)
    axes[0, 0].set_ylabel("Temps simulé jusqu'aux arrivées (s)")
    axes[1, 0].set_ylabel("Mémoire de prévision retenue (KiB)")
    budget = max(row["forecast_budget_bytes"] for row in rows) / 1024
    arrivals = sum(row["agents"] for row in rows if row["platform"] == platforms[0])
    fig.suptitle(f"Trois lissages publics · {arrivals} arrivées par plateforme\n"
                 f"Quota utilisateur de prévision : {budget:g} KiB · seuils d'origine")
    axes[0, 0].legend(fontsize=8)
    fig.supxlabel("Barres : médianes des six variantes de pose/ordre ; traits : minimum–maximum.\n"
                  "Durées simulées et mémoire observées ; aucune comparaison de gain CPU.")
    args.output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(args.output, dpi=150)
    plt.close(fig)


if __name__ == "__main__":
    main()
