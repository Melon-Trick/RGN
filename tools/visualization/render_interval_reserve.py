"""Render a continuous-pair native witness; reserves are measurements, not tuning."""
import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


def render(reference: Path, candidate: Path, output: Path) -> None:
    before, after = [json.loads(path.read_text(encoding="utf-8"))
                     for path in (reference, candidate)]
    for key in ("first", "second", "radius_sum_m", "gap_m",
                "global_reserve_m", "interval_reserve_m"):
        if before[key] != after[key]:
            raise ValueError(f"different native witness geometry: {key}")
    figure, axes = plt.subplots(1, 2, figsize=(11, 4.5))
    for key, label, color in (("first", "Mobile", "#177b91"),
                              ("second", "Stationnaire", "#c16a21")):
        points = after[key]
        axes[0].plot([p[0] for p in points], [p[1] for p in points],
                     "o-", label=label, color=color)
    axes[0].axvspan(0, 1, color="#177b91", alpha=.1, label="Intervalle comparé")
    axes[0].set(xlabel="Temps (s)", ylabel="X (m)", title="Prévisions natives identiques")
    axes[0].legend(fontsize=8)
    values = [after[key] * 1e6 for key in
              ("global_reserve_m", "gap_m", "interval_reserve_m")]
    bars = axes[1].bar(["Réserve globale", "Écart physique", "Réserve locale"], values,
                       color=["#bb6848", "#657386", "#177b91"])
    axes[1].bar_label(bars, fmt="%.2f µm", padding=4, fontsize=9)
    axes[1].set(ylabel="Distance (µm)", ylim=(0, max(values) * 1.25),
                title="Même formule : 2 × 32 × ε × magnitude")
    figure.suptitle(f"Certificat continu : {before['accepted']} → {after['accepted']} · "
                   f"travail {before['pair_checks']} → {after['pair_checks']}\n"
                   "Rayons et coefficient conservés ; seul l’intervalle borne la réserve")
    for axis in axes:
        axis.grid(axis="y", alpha=.2)
    figure.tight_layout(rect=(0, 0, 1, .87))
    output.parent.mkdir(parents=True, exist_ok=True)
    figure.savefig(output, dpi=150)
    plt.close(figure)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("output", type=Path)
    arguments = parser.parse_args()
    render(arguments.reference, arguments.candidate, arguments.output)
