"""Render emitted Volume query timers with their unchanged reference controls."""
import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


def render(source, output):
    data = json.loads(source.read_text(encoding="utf-8"))
    rows = []
    for name, entry in data["benchmarks"].items():
        for direction, check in enumerate(entry["internal_timing"]):
            if not check["passed"] or not check["reference_control"]["passed"]:
                raise ValueError("A speed comparison needs passing reference controls")
            rows.append((name.removeprefix("flight-") + (" aller" if direction == 0 else " retour"),
                         check["distributions"]))
    if not rows:
        raise ValueError("No measured queries")
    figure, axis = plt.subplots(figsize=(11, 5.5))
    roles = (("reference", "#bc741d", "Référence"),
             ("candidate", "#007d91", "Support réutilisé"),
             ("reference_control", "#7764a6", "Contrôle de référence"))
    maximum = 0.0
    for offset, (role, color, label) in zip((-.25, 0, .25), roles):
        values = [distributions[role]["median_ms"] for _, distributions in rows]
        maximum = max(maximum, *values)
        bars = axis.barh([index + offset for index in range(len(rows))], values,
                         height=.22, color=color, label=label)
        for bar, value in zip(bars, values):
            axis.annotate(f"{value:.1f}", (value, bar.get_y() + bar.get_height()/2),
                          xytext=(5, 0), textcoords="offset points", va="center", fontsize=9)
    axis.set(yticks=range(len(rows)), yticklabels=[name for name, _ in rows],
             xlim=(0, maximum * 1.13), xlabel="Temps interne médian de la recherche (ms)")
    axis.invert_yaxis()
    axis.grid(axis="x", alpha=.2)
    axis.set_axisbelow(True)
    axis.spines[["top", "right"]].set_visible(False)
    axis.legend(loc="lower right", frameon=False)
    figure.suptitle("Volume · support géométrique partagé", fontsize=18)
    counts = "/".join(str(count) for count in sorted(
        {dist["count"] for _, distributions in rows for dist in distributions.values()}))
    figure.text(.5, .90, f"{data['environment']['system']} · recherches fines · {counts} triplets par trajet",
                ha="center", fontsize=11)
    figure.text(.5, .035, "Même terrain, rayon et quotas · résultats et allocations conservés · axes communs",
                ha="center", fontsize=10)
    figure.tight_layout(rect=(0, .07, 1, .88))
    output.parent.mkdir(parents=True, exist_ok=True)
    figure.savefig(output, dpi=150)
    plt.close(figure)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    render(args.source, args.output)
