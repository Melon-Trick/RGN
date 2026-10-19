"""Compare controlled native query timings and separate Callgrind instruction counts."""
import argparse
import json
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt


def instructions(path):
    lines = path.read_text(encoding="utf-8").splitlines()
    assert "events: Ir" in lines
    return int(next(line.split(":", 1)[1] for line in lines if line.startswith("totals:")))


def render(timing, reference_profile, candidate_profile, output):
    evidence = json.loads(timing.read_text(encoding="utf-8"))
    assert evidence["passed"]
    cases = list(evidence["workloads"])
    count = int(evidence["benchmarks"][cases[0]]["samples"]["candidate"][0]["queries"])
    colors = {"reference": "#788794", "candidate": "#218b86"}
    labels = {"reference": "Référence", "candidate": "Optimisé"}
    fig, axes = plt.subplots(1, 2, figsize=(11, 5.8))
    maximum = 0
    for role, offset in [("reference", -.18), ("candidate", .18)]:
        values = [evidence["workloads"][case]["inner_timing"]["distributions"][role] for case in cases]
        medians = [value["median_ms"] for value in values]
        errors = [[value["median_ms"]-value["min_ms"] for value in values],
                  [value["max_ms"]-value["median_ms"] for value in values]]
        axes[0].bar([i+offset for i in range(len(cases))], medians, .36,
                    yerr=errors, capsize=3, color=colors[role], label=labels[role])
        maximum = max(maximum, max(value["max_ms"] for value in values))
    for i, case in enumerate(cases):
        row = evidence["workloads"][case]["inner_timing"]["distributions"]
        gain = 100*(1-row["candidate"]["median_ms"]/row["reference"]["median_ms"])
        axes[0].text(i, max(row[role]["max_ms"] for role in colors), f"−{gain:.1f}%",
                     ha="center", va="bottom", fontsize=9)
    axes[0].set(xticks=range(len(cases)), xticklabels=cases, ylabel="Temps natif (ms)",
                title=f"{count} préparations · médianes, min/max", ylim=(0, maximum*1.16))
    totals = [instructions(reference_profile), instructions(candidate_profile)]
    axes[1].bar([0, 1], [value/1e6 for value in totals], color=list(colors.values()), width=.55)
    axes[1].set(xticks=[0, 1], xticklabels=list(labels.values()), ylabel="Instructions (millions)",
                title="1 préparation · client instrumenté", ylim=(0, max(totals)/1e6*1.2))
    for i, value in enumerate(totals):
        axes[1].text(i, value/1e6, f"{value/1e6:.2f} M", ha="center", va="bottom")
    for axis in axes:
        axis.grid(axis="y", alpha=.15)
        axis.set_axisbelow(True)
    fig.suptitle("Intervalles partagés · GCC 13 Linux Release · sorties et quotas conservés")
    handles, names = axes[0].get_legend_handles_labels()
    fig.legend(handles, names, ncol=2, loc="lower center", bbox_to_anchor=(.5, .075), frameon=False)
    fig.text(.5, .025, "Timings non instrumentés et instructions Callgrind : mesures distinctes, périmètres finis",
             ha="center", fontsize=9)
    fig.tight_layout(rect=(0, .15, 1, .94))
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=160)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("timing", type=Path)
    parser.add_argument("reference_profile", type=Path)
    parser.add_argument("candidate_profile", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    render(args.timing, args.reference_profile, args.candidate_profile, args.output)
