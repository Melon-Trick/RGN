"""Render unchanged resource gate failures from a retained CBS comparison."""
import argparse
from collections import Counter
import json
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt


def render(source, output, configuration):
    result = json.loads(source.read_text(encoding="utf-8"))
    if result["passed"] or not result["rejected"]:
        raise ValueError("Expected a rejected comparison")
    failures = [r for mode in result["modes"] for r in mode["resource_failures"]]
    increases = Counter(int(r["after"]) - int(r["before"]) for r in failures)
    if not increases or min(increases) <= 0:
        raise ValueError("Expected positive resource regressions")
    values = sorted(increases)
    figure, axis = plt.subplots(figsize=(9, 5), facecolor="#f4f7fa")
    axis.bar([str(v) for v in values], [increases[v] for v in values], color="#bc5858", width=.6)
    for index, value in enumerate(values):
        axis.text(index, increases[value]+.2, str(increases[value]), ha="center")
    axis.set(xlabel="Contrôles natifs supplémentaires par cas", ylabel="Cas refusés par le garde",
             ylim=(0, max(increases.values())+2))
    axis.grid(axis="y", alpha=.18); axis.set_axisbelow(True)
    axis.spines[["top", "right"]].set_visible(False)
    figure.suptitle("CBS · consultations dominées : essai rejeté", fontsize=16, y=.97)
    figure.text(.5, .89, configuration, ha="center", fontsize=10)
    figure.text(.5, .03,
                f"{len(failures)} hausses conservées · gate inchangé · baisse totale insuffisante pour qualifier le candidat",
                ha="center", fontsize=9)
    figure.subplots_adjust(top=.81, bottom=.18, left=.12, right=.97)
    figure.savefig(output, dpi=140, facecolor=figure.get_facecolor()); plt.close(figure)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--configuration", required=True)
    args = parser.parse_args()
    render(args.source, args.output, args.configuration)
