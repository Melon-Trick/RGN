"""Render measured CBS deltas with the original scene configurations and quotas."""
import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.ticker import MaxNLocator


def render(rows, output, *, title="CBS · historique dans la capacité déjà admise",
           footer="Deux scènes à 12 arrivent ; huit scènes à 24 restent refusées au quota."):
    labels = [row["name"].replace("catalog-", "").replace("-volume-False", " aller")
              .replace("-volume-True", " retour").replace("mixed", "mixte")
              .replace("order", "ordre").replace("transform", "repère") for row in rows]
    figure, axes = plt.subplots(1, 2, figsize=(12, 6))
    for axis, metric, axis_title in zip(axes, ("expansions", "search_bytes"),
                                   ("Écart de contrôles", "Écart de scratch PMR · octets")):
        values = [row["candidate"]["catalog"][metric] - row["baseline"]["catalog"][metric]
                  for row in rows]
        axis.barh(labels, values, color=["#b84646" if value > 0 else "#25835b" for value in values])
        extent = max(1, max(abs(v) for v in values))
        axis.set_xlim(min(values + [-1]) * 1.3, max(values + [1]) + extent * .15)
        axis.axvline(0, color="#666666", linewidth=.8)
        axis.set_title(axis_title)
        axis.xaxis.set_major_locator(MaxNLocator(nbins=4))
        axis.invert_yaxis()
        axis.grid(axis="x", alpha=.2)
        axis.set_axisbelow(True)
        for i, value in enumerate(values):
            axis.annotate(f"{value:+,}".replace(",", " ") if value else "0",
                          (value, i), xytext=(-5 if value < 0 else 5, 0),
                          textcoords="offset points", va="center",
                          ha="right" if value < 0 else "left", fontsize=9)
    figure.suptitle(title, fontsize=14)
    figure.text(.5, .915, "Clang 22 · Linux x86_64 · Release CPU · mêmes scènes et quotas", ha="center")
    figure.text(.5, .025, "Vert : baisse ou égalité · rouge : hausse interdite\n"
                + footer, ha="center")
    figure.tight_layout(rect=(0, .09, 1, .90))
    figure.savefig(output, dpi=160)
    plt.close(figure)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--title", default="CBS · historique dans la capacité déjà admise")
    parser.add_argument("--footer", default="Deux scènes à 12 arrivent ; huit scènes à 24 restent refusées au quota.")
    args = parser.parse_args()
    render(json.loads(args.source.read_text(encoding="utf-8")), args.output,
           title=args.title, footer=args.footer)


if __name__ == "__main__":
    main()
