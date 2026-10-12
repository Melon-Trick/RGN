"""Render controlled catalog timings or an emitted timer from a calibration report."""

import argparse
import json
import math
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.ticker import MaxNLocator


def render(source, destination, catalog, scenario, context, benchmark=None, metric=None, title=None):
    data = json.loads(source.read_text(encoding="utf-8"))
    roles = (("before", "#bc741d", "Référence · code avant"),
             ("after", "#007d91", "Candidat · code actuel"),
             ("before_control", "#7764a6", "Contrôle · même référence"))
    heading = title or "Évitement · stabilité des mesures"
    warmups = {}
    if benchmark:
        entry = data["benchmarks"][benchmark]
        check = entry["internal_timing"]
        if data.get("purpose") != "timing-calibration" or check["metric"] != metric:
            raise ValueError("Expected a calibration with the selected internal timer")
        aliases = {"before": "reference", "after": "candidate", "before_control": "reference_control"}
        samples = {role: [float(row[metric]) for row in entry["samples"][alias]] for role, alias in aliases.items()}
        warmups = {role: [float(rows[alias][metric]) for rows in entry["warmups"] if alias in rows]
                   for role, alias in aliases.items()}
        heading = title or "Calibration · stabilité des mesures"
        scenario = f"{benchmark} · {metric}"
        roles = tuple((role, color, label.split(" · ")[0] + " · même binaire") for role, color, label in roles)
    else:
        entry = data["catalogs"][catalog]
        check = entry["timing"][scenario]
        samples = {role: [float(row[scenario]["wall_clock_milliseconds"]) for row in entry["samples"][role]]
                   for role, _, _ in roles}
    if (len({len(values) for values in samples.values()}) != 1
            or len(samples["before"]) < 2
            or any(not math.isfinite(value) or value <= 0 for values in samples.values() for value in values)):
        raise ValueError("Expected equal sets of positive finite controlled timing samples")
    limit = check["maximum_allowed_median_ms"]
    if not math.isfinite(limit) or limit <= 0:
        raise ValueError("Expected a positive finite median limit")
    ceiling = check.get("ceiling_ms")
    if ceiling is not None and (not math.isfinite(ceiling) or ceiling <= 0):
        raise ValueError("Expected a positive finite absolute ceiling")
    if any(not math.isfinite(value) or value <= 0 for values in warmups.values() for value in values):
        raise ValueError("Expected positive finite warmup times")
    plt.rcParams.update({"font.family": "DejaVu Sans", "font.size": 11})
    fig = plt.figure(figsize=(14, 8), facecolor="#f5f7fa")
    fig.text(.07, .935, heading, fontsize=24, weight="bold", color="#1e3043")
    fig.text(.07, .89, scenario, fontsize=14, color="#526779")
    ax = fig.add_axes((.09, .32, .84, .49), facecolor="#f5f7fa")
    for role, color, label in roles:
        initial = warmups.get(role, [])
        ax.plot(range(1 - len(initial), len(samples[role]) + 1), initial + samples[role],
                marker="o", lw=2, color=color, label=label)
    ax.axhline(limit, color="#b94763", ls="--", label="Limite · médiane admissible du candidat")
    if ceiling is not None:
        ax.axhline(ceiling, color="#374b5e", ls=":", label="Plafond · chaque mesure, chauffe comprise")
    ax.set_ylim(0, max(limit, ceiling or 0, *(value for values in samples.values() for value in values),
                       *(value for values in warmups.values() for value in values)) * 1.12)
    ax.set_ylabel("Temps interne (ms)" if benchmark else "Temps du scénario (ms)")
    ax.set_xlabel("Chauffes ≤ 0 · triplets ≥ 1 · trois rôles, un même binaire" if benchmark
                  else "Triplet · candidat entre deux exécutions de la référence")
    ax.xaxis.set_major_locator(MaxNLocator(integer=True))
    ax.grid(axis="y", alpha=.2)
    ax.spines[["top", "right"]].set_visible(False)
    ax.legend(loc="upper left", bbox_to_anchor=(-.04, -.19), frameon=False, ncol=2, fontsize=10)
    medians = check["distributions"]
    fig.text(.07, .105 if benchmark else .125, "Médianes (ms) · référence "
             f"{medians['reference']['median_ms']:.2f} · candidat {medians['candidate']['median_ms']:.2f}"
             f" · contrôle {medians['reference_control']['median_ms']:.2f}", color="#1e3043")
    verdict = {"passed": "conforme", "inconclusive": "non concluant · contrôle instable",
               "ceiling_exceeded": "refusé · au moins une mesure dépasse le plafond",
               "limit_exceeded": "refusé · médiane du candidat trop élevée"}[check["verdict"]]
    fig.text(.07, .065 if benchmark else .08, f"Scénario : {verdict}", color="#1e3043", weight="bold")
    fig.text(.07, .025 if benchmark else .035, context, color="#526779", fontsize=10)
    destination.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(destination, dpi=150, facecolor=fig.get_facecolor())
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--catalog")
    mode.add_argument("--benchmark")
    parser.add_argument("--scenario")
    parser.add_argument("--metric-ms")
    parser.add_argument("--context", default="")
    parser.add_argument("--title", help="Override the heading for a different measured feature")
    args = parser.parse_args()
    if (args.catalog and not args.scenario) or (args.benchmark and not args.metric_ms):
        parser.error("Use --catalog with --scenario, or --benchmark with --metric-ms")
    render(args.source, args.destination, args.catalog, args.scenario, args.context,
           args.benchmark, args.metric_ms, args.title)
