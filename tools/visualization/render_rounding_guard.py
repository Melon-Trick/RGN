"""Compare recorded native forecast refusals; never recompute navigation."""

import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--case", action="append", required=True)
    parser.add_argument("--configuration", required=True)
    args = parser.parse_args()
    reports = []
    for case in args.case:
        pair = [json.loads((folder / case / "report.json").read_text(encoding="utf-8"))
                for folder in (args.reference, args.candidate)]
        scenes = [(folder / case / "scene.json").read_bytes()
                  for folder in (args.reference, args.candidate)]
        if scenes[0] != scenes[1]:
            raise ValueError(f"Changed scene: {case}")
        reports.append(pair)
    metrics = [("Refus de prévision", lambda r: r["outcomes"]["forecast_rejected"]),
               ("Refus réutilisés par temporisation", lambda r: r["paced_refusals"])]
    fig, axes = plt.subplots(1, 2, figsize=(12, 4.8), constrained_layout=True)
    positions = np.arange(len(reports))
    labels = [case.replace("slower-", "").replace("-identity", "")
              .replace("-candidate", " · permis").replace("-optout", " · sans permission")
              for case in args.case]
    for axis, (title, metric) in zip(axes, metrics):
        for role, offset, color, label in [(0, -.19, "#ad6550", "Avant"),
                                            (1, .19, "#147b78", "Après")]:
            counts = [metric(pair[role]["avoidance_intent_runtime"]) for pair in reports]
            bars = axis.bar(positions + offset, counts, width=.36, color=color, label=label)
            axis.bar_label(bars, padding=3)
        axis.set(title=title, xticks=positions, xticklabels=labels, ylabel="Compteur natif")
        axis.set_ylim(0, max(1, max(metric(r["avoidance_intent_runtime"])
                                  for pair in reports for r in pair)) * 1.18)
        axis.grid(axis="y", alpha=.15)
        axis.legend()
    outcomes = [f"{label} : {a['steps']}→{b['steps']} pas, "
                f"{a['navigation']}→{b['navigation']}"
                for label, (a, b) in zip(labels, reports)]
    fig.suptitle("Arrondi cinématique : refus numériques et temporisation")
    fig.supxlabel(args.configuration + "\n" + "\n".join(outcomes) +
                  "\nLes refus temporisés peuvent être inclus dans les refus de prévision ; ne pas additionner.",
                  fontsize=8)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(args.output, dpi=150)
    plt.close(fig)


if __name__ == "__main__":
    main()
