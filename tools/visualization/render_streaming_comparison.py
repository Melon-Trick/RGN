"""Plot measured pairs from compare_ground_streaming.py; requires matplotlib.

Usage: python render_streaming_comparison.py comparison.json image.png
"""

import argparse
import json
import math
from pathlib import Path
import statistics

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.ticker import MaxNLocator


def render(source, destination, baseline, context):
    data = json.loads(source.read_text(encoding="utf-8"))
    ceiling = float(next(line.split("<=", 1)[1] for line in
                         baseline.read_text(encoding="utf-8").splitlines()
                         if line.startswith("query_total_ms<=")))
    samples = {name: [row["query_total_ms"] for row in data["samples"][name]]
               for name in ("before", "after")}
    if (not math.isfinite(ceiling) or ceiling <= 0 or data["rounds"] < 2
            or any(len(values) != data["rounds"] for values in samples.values())
            or any(not math.isfinite(value) or value < 0
                   for values in samples.values() for value in values)):
        raise ValueError("Expected equal pairs of finite nonnegative measured times")
    before, after = (statistics.median(samples[name]) for name in ("before", "after"))
    improvement = 100 * (1 - after / before) if before else 0
    passed = sum(value <= ceiling for value in samples["after"])
    invariants = data["invariants"]
    plt.rcParams.update({"font.family": "DejaVu Sans", "font.size": 11})
    fig = plt.figure(figsize=(13, 7), facecolor="#f5f7fa")
    fig.text(.065, .925, "Streaming · temps des requêtes", fontsize=24,
             weight="bold", color="#1e3043")
    fig.text(.065, .875,
             f"{int(invariants['query_repetitions'])} requêtes par lot · "
             f"{int(invariants['triangles']):,} triangles · "
             f"{int(invariants['tiles'])} tuiles".replace(",", " "), color="#526779")
    ax = fig.add_axes((.09, .32, .85, .48), facecolor="#f5f7fa")
    pairs = range(1, data["rounds"] + 1)
    for name, color, label in (("before", "#bc741d", "Avant · code de référence"),
                                ("after", "#007d91", "Actuel · code mesuré")):
        ax.plot(pairs, samples[name], marker="o", lw=2.5, color=color, label=label)
    ax.axhline(ceiling, color="#b94763", ls="--", lw=1.6,
               label=f"Plafond · limite de {ceiling:g} ms par lot")
    ax.set_ylim(0, max(ceiling, *samples["before"], *samples["after"]) * 1.12)
    ax.set_ylabel("Temps du lot (ms)")
    ax.set_xlabel("Paire de mesures · ordre avant/après alterné")
    ax.xaxis.set_major_locator(MaxNLocator(integer=True))
    ax.grid(axis="y", alpha=.2)
    ax.spines[["top", "right"]].set_visible(False)
    ax.legend(loc="upper left", bbox_to_anchor=(-.03, -.20), frameon=False,
               ncol=3, fontsize=10)
    fig.text(.065, .115, f"Médiane avant  {before:.1f} ms", color="#bc741d", weight="bold")
    fig.text(.365, .115, f"Médiane actuelle  {after:.1f} ms", color="#007d91", weight="bold")
    fig.text(.695, .115, f"Baisse  {improvement:.1f} % · {passed}/{data['rounds']} sous plafond",
             color="#1e3043", weight="bold")
    fig.text(.065, .045, context, fontsize=10, color="#526779")
    destination.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(destination, dpi=160, facecolor=fig.get_facecolor())
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path)
    parser.add_argument("--baseline", type=Path, default=Path(__file__).resolve().parents[2]
                        / "test/benchmarks/baselines/native/ground-streaming.txt")
    parser.add_argument("--context", default="")
    args = parser.parse_args()
    render(args.source, args.destination, args.baseline, args.context)
