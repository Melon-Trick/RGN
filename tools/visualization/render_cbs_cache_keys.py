"""Render measured CBS scratch with unchanged work and original Studio quotas."""
import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


def render(rows, output, *, reference_key="baseline", candidate_label="Clés compactes",
           title="CBS · même recherche · 16 384 octets de scratch économisés",
           legend_label="cache compact"):
    labels = [row["name"].replace("catalog-", "").replace("-volume-False", " aller")
              .replace("-volume-True", " retour").replace("mixed", "mixte")
              .replace("order", "ordre").replace("transform", "rotation") for row in rows]
    old = [row[reference_key]["catalog"]["search_bytes"] / (1024 * 1024) for row in rows]
    new = [row["candidate"]["catalog"]["search_bytes"] / (1024 * 1024) for row in rows]
    figure, axes = plt.subplots(1, 2, figsize=(12, 6), gridspec_kw={"width_ratios": [2, 1]})
    axis, work = axes
    positions = list(range(len(rows)))
    axis.barh([i - .18 for i in positions], old, height=.35, color="#a8adb7", label="Référence")
    axis.barh([i + .18 for i in positions], new, height=.35, color="#25835b", label=candidate_label)
    axis.set_yticks(positions, labels)
    axis.set_xlim(0, max(old) * 1.08)
    axis.set_xlabel("Pic scratch PMR · Mio")
    axis.legend(loc="upper center", bbox_to_anchor=(.5, 1.08), ncol=2)
    values = [row["candidate"]["catalog"]["expansions"] for row in rows]
    work.barh(positions, values, height=.6, color="#497da5")
    work.set_yticks(positions, [])
    work.set_xlim(0, 1_100_000)
    work.set_xlabel("Contrôles · identiques à la référence")
    for i, value in enumerate(values):
        inside = value >= 250000
        work.text(value - 25000 if inside else value + 25000, i,
                  f"{value:,}".replace(",", " "), va="center",
                  ha="right" if inside else "left", fontsize=8,
                  color="white" if inside else "#333333")
    for panel in axes:
        panel.invert_yaxis()
        panel.grid(axis="x", alpha=.2)
        panel.set_axisbelow(True)
    figure.suptitle(title, fontsize=14)
    figure.text(.5, .915, "Clang 22 · Linux x86_64 · Release CPU · mêmes scènes et quotas", ha="center")
    figure.text(.5, .025, f"Gris : référence · vert : {legend_label} · bleu : travail inchangé\n"
                "Deux scènes à 12 arrivent ; huit scènes à 24 restent refusées au quota.", ha="center")
    figure.tight_layout(rect=(0, .075, 1, .90))
    figure.savefig(output, dpi=160)
    plt.close(figure)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    render(json.loads(args.source.read_text(encoding="utf-8")), args.output)


if __name__ == "__main__":
    main()
