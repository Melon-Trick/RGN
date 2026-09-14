"""Render recorded per-scenario reference/candidate/control times from a catalog report."""

import argparse
import json
import math
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.ticker import MaxNLocator


def render(source, destination, catalog, scenario, context):
    entry = json.loads(source.read_text(encoding="utf-8"))["catalogs"][catalog]
    check = entry["timing"][scenario]
    roles = (("before", "#bc741d", "Référence · code avant"),
             ("after", "#007d91", "Candidat · code actuel"),
             ("before_control", "#7764a6", "Contrôle · même référence"))
    samples = {role: [float(row[scenario]["wall_clock_milliseconds"]) for row in entry["samples"][role]]
               for role, _, _ in roles}
    if (len({len(values) for values in samples.values()}) != 1
            or len(samples["before"]) < 2
            or any(not math.isfinite(value) or value <= 0 for values in samples.values() for value in values)):
        raise ValueError("Expected equal sets of positive finite controlled timing samples")
    limit = check["maximum_allowed_median_ms"]
    if not math.isfinite(limit) or limit <= 0:
        raise ValueError("Expected a positive finite median limit")
    plt.rcParams.update({"font.family": "DejaVu Sans", "font.size": 11})
    fig = plt.figure(figsize=(14, 8), facecolor="#f5f7fa")
    fig.text(.07, .935, "Évitement · stabilité des mesures", fontsize=24, weight="bold", color="#1e3043")
    fig.text(.07, .89, scenario, fontsize=14, color="#526779")
    ax = fig.add_axes((.09, .32, .84, .49), facecolor="#f5f7fa")
    for role, color, label in roles:
        ax.plot(range(1, len(samples[role]) + 1), samples[role], marker="o", lw=2, color=color, label=label)
    ax.axhline(limit, color="#b94763", ls="--", label="Limite · médiane admissible du candidat")
    ax.set_ylim(0, max(limit, *(value for values in samples.values() for value in values)) * 1.12)
    ax.set_ylabel("Temps du scénario (ms)")
    ax.set_xlabel("Triplet · candidat entre deux exécutions de la référence")
    ax.xaxis.set_major_locator(MaxNLocator(integer=True))
    ax.grid(axis="y", alpha=.2)
    ax.spines[["top", "right"]].set_visible(False)
    ax.legend(loc="upper left", bbox_to_anchor=(-.04, -.19), frameon=False, ncol=2, fontsize=10)
    medians = check["distributions"]
    fig.text(.07, .125, "Médianes (ms) · référence "
             f"{medians['reference']['median_ms']:.2f} · candidat {medians['candidate']['median_ms']:.2f}"
             f" · contrôle {medians['reference_control']['median_ms']:.2f}", color="#1e3043")
    verdict = {"passed": "conforme", "inconclusive": "non concluant · contrôle instable",
               "limit_exceeded": "refusé · médiane du candidat trop élevée"}[check["verdict"]]
    fig.text(.07, .08, f"Scénario : {verdict}", color="#1e3043", weight="bold")
    fig.text(.07, .035, context, color="#526779", fontsize=10)
    destination.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(destination, dpi=150, facecolor=fig.get_facecolor())
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path)
    parser.add_argument("--catalog", required=True)
    parser.add_argument("--scenario", required=True)
    parser.add_argument("--context", default="")
    args = parser.parse_args()
    render(args.source, args.destination, args.catalog, args.scenario, args.context)
