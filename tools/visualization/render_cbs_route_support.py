"""Plot measured native catalog work and the controlled eight-catalog duration."""
import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("summary", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    data = json.loads(args.summary.read_text(encoding="utf-8"))
    rows = data["native_catalogs"]
    figure, (work, duration) = plt.subplots(
        1, 2, figsize=(13, 4.8), gridspec_kw={"width_ratios": [3, 1]}
    )
    colors = ("#247e9b", "#26845a")
    for index, role in enumerate(("reference", "candidate")):
        values = [row[role]["expansions"] for row in rows]
        positions = [x + (index - .5) * .36 for x in range(len(rows))]
        bars = work.bar(positions, values, .34, color=colors[index], label=("Avant", "Après")[index])
        for bar, value in zip(bars, values):
            work.annotate(f"{value:,}".replace(",", " "),
                          (bar.get_x() + bar.get_width() / 2, bar.get_height()),
                          xytext=(0, 5), textcoords="offset points", ha="center", fontsize=9)
    work.set_xticks(range(len(rows)), [str(row["agents"]) for row in rows])
    work.set_xlabel("Participants · mêmes valeurs dans les deux sens")
    work.set_ylabel("Contrôles natifs")
    work.set_ylim(0, max(row["reference"]["expansions"] for row in rows) * 1.14)
    work.ticklabel_format(axis="y", style="plain")
    work.grid(axis="y", alpha=.2)
    work.set_axisbelow(True)
    work.legend(frameon=False)
    timing = data["catalog_timing"]
    times = [timing["reference_median_ms"], timing["candidate_median_ms"]]
    bars = duration.bar([0, 1], times, color=colors)
    for bar, value in zip(bars, times):
        duration.annotate(f"{value:.1f} ms".replace(".", ","),
                          (bar.get_x() + bar.get_width() / 2, bar.get_height()),
                          xytext=(0, 5), textcoords="offset points", ha="center", fontsize=10)
    duration.set_xticks([0, 1], ["Avant", "Après"])
    duration.set_ylabel("Médiane · huit catalogues (ms)")
    duration.set_ylim(0, max(times) * 1.15)
    duration.grid(axis="y", alpha=.2)
    duration.set_axisbelow(True)
    figure.suptitle("CBS · élimination des routes prouvées impossibles", fontsize=17)
    figure.text(.5, .9, "Linux x86_64 · Clang 22 Release · CPU · quotas inchangés",
                ha="center", fontsize=11)
    figure.text(.5, .025,
                "Bleu : référence · vert : intégré · 8 tours avec contrôles de référence stables",
                ha="center", fontsize=10)
    figure.tight_layout(rect=(0, .065, 1, .88))
    figure.savefig(args.output, dpi=160)
    plt.close(figure)


if __name__ == "__main__":
    main()
