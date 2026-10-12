"""Render native automatic-preview resources; no timing or arrival verdict."""
import argparse
import json
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


def render(rows, output):
    selected = [r for r in rows if r["mode"] == "automatic" and r["case"].endswith("-exact")]
    if len(selected) != 8 or len({r["case"] for r in selected}) != 8:
        raise ValueError("Expected eight distinct original exact previews")
    policies = {(r["maximum_seconds"], r["maximum_bytes"]) for r in selected}
    if len(policies) != 1:
        raise ValueError("Expected one declared time/memory policy")
    seconds, byte_limit = policies.pop()
    labels = [r["case"].removeprefix("catalog-24-volume-").removesuffix("-exact")
              .replace("False", "Aller").replace("True", "Retour")
              .replace("mixed", "corps").replace("order", "ordre").replace("transform", "repère")
              for r in selected]
    colors = {0: "#15803d", 4: "#b45309", 7: "#b91c1c"}
    values = [r["catalog"] for r in selected]
    if any(v["status"] not in colors for v in values):
        raise ValueError("Unrecognized native admission result")
    figure, axes = plt.subplots(2, 1, figsize=(11, 8), constrained_layout=True)
    x = np.arange(len(selected))
    for axis, key, divisor, ylabel in ((axes[0], "expansions", 1e6, "Travail admis (millions)"),
                                       (axes[1], "search_bytes", 2**20, "Pic de recherche admis (Mio)")):
        bars = axis.bar(x, [v[key] / divisor for v in values], color=[colors[v["status"]] for v in values])
        for bar, value in zip(bars, values):
            axis.annotate(f"{value[key] / divisor:.2f}",
                          (bar.get_x() + bar.get_width()/2, bar.get_height()),
                          xytext=(0, 4), textcoords="offset points", ha="center", fontsize=9)
        axis.set_xticks(x, labels, rotation=12)
        axis.set_ylabel(ylabel)
        axis.set_ylim(bottom=0, top=max(v[key] / divisor for v in values) * 1.2)
        axis.grid(axis="y", alpha=.2)
        axis.set_axisbelow(True)
    figure.suptitle(f"CBS automatique · {seconds:g} s après préparation · {byte_limit / 2**20:g} Mio · huit exacts à 24", fontsize=14)
    axes[0].set_title("GCC13 Release · CPU · aucun pas simulé · même géométrie et objectif")
    axes[1].set_title("Vert : aperçu admis · rouge : échéance · orange : budget mémoire")
    output.parent.mkdir(parents=True, exist_ok=True)
    figure.savefig(output, dpi=150)
    plt.close(figure)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    render(json.loads(args.source.read_text(encoding="utf-8")), args.output)
