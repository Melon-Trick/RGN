"""Render paired native domain-composition work and admitted PMR receipts.

Input is the CSV emitted by rgn.cbs-minimal-composition. All success/noPath
cases are included; quotas stay fixed. No process memory or timing claim.
"""
import argparse
import csv
from collections import defaultdict
from pathlib import Path
from statistics import mean

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


def grouped(source):
    groups = defaultdict(list)
    with source.open(encoding="utf-8", newline="") as stream:
        for row in csv.DictReader(stream):
            groups[int(row["routes"]), float(row["factor"])].append(row)
    if not groups:
        raise ValueError("Empty native comparison")
    return sorted(groups.items())


def render(source, output, guidance="configured"):
    groups = grouped(source)
    labels = [f"{routes} route{'s' if routes > 1 else ''} · "
              + (f"EES {factor:g}" if guidance == "ees" else
                 "exact" if factor == 1 else f"borné {factor:g}")
              for (routes, factor), _ in groups]
    positions = range(len(groups))
    figure, axes = plt.subplots(1, 2, figsize=(11, 6.5))
    for axis, metric, title in zip(axes, ("work", "peak"),
                                   ("Contrôles moyens par recherche", "Pic maximal par groupe · Kio")):
        combined = []
        for index, (prefix, label, color) in enumerate(
                [("minimal", "Minimal", "#848e9e"), ("optimized", "Relatif", "#3976b8")]):
            values = []
            for _, rows in groups:
                raw = [int(row[f"{prefix}_{metric}"]) for row in rows]
                values.append(mean(raw) if metric == "work" else max(raw) / 1024)
            combined.extend(values)
            axis.barh([position + (index - .5) * .36 for position in positions],
                      values, height=.34, color=color, label=label)
        axis.set_xlim(0, max(combined) * 1.1)
        axis.set_yticks(positions, labels if axis is axes[0] else [])
        axis.invert_yaxis()
        axis.set_xlabel(title)
        axis.grid(axis="x", alpha=.2)
        axis.set_axisbelow(True)
    figure.legend(*axes[0].get_legend_handles_labels(), loc="upper center",
                  bbox_to_anchor=(.5, .88), ncol=2, frameon=False)
    cases = sum(len(rows) for _, rows in groups)
    figure.suptitle("CBS · composition minimale / relative", fontsize=15)
    figure.text(.5, .92, f"GCC13 · Windows Release · {cases:,} comparaisons finies".replace(",", " "), ha="center")
    figure.text(.5, .03, "Gris : options seules · bleu : domaine relatif et bornes\n"
                "Même moteur et services physiques · 1 M contrôles / 4 096 nœuds / 64 Mio · aucun temps mesuré",
                ha="center", fontsize=9)
    figure.tight_layout(rect=(0, .09, 1, .90))
    figure.savefig(output, dpi=160)
    plt.close(figure)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--guidance", choices=("configured", "ees"), default="configured")
    args = parser.parse_args()
    render(args.source, args.output, args.guidance)


if __name__ == "__main__":
    main()
