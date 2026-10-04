"""Render measured CBS peak scratch differences against the exact current baseline."""
import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    rows = json.loads(args.source.read_text(encoding="utf-8"))
    labels = [r["name"].removeprefix("catalog-").replace("-volume-", " ")
              .replace("False", "aller").replace("True", "retour")
              .replace("mixed", "corps").replace("order", "ordre")
              .replace("transform", "repère") for r in rows]
    values = [r["candidate"]["catalog"]["search_bytes"]
              - r["baseline"]["catalog"]["search_bytes"] for r in rows]
    figure, axis = plt.subplots(figsize=(10.5, 5.8))
    bars = axis.barh(labels, values, color=["#bd4558" if v > 0 else "#26845a" for v in values])
    for bar, value in zip(bars, values):
        axis.annotate(f"{value:+,}".replace(",", " "),
                      (bar.get_width(), bar.get_y() + bar.get_height()/2),
                      xytext=(5 if value >= 0 else -5, 0), textcoords="offset points",
                      ha="left" if value >= 0 else "right", va="center", fontsize=10)
    axis.invert_yaxis()
    axis.axvline(0, color="#233849", linewidth=1)
    axis.set_xlim(min(-1, min(values))*1.25, max(1, max(values))*1.25)
    axis.set_xlabel("Variation mesurée du pic scratch (octets)")
    axis.grid(axis="x", alpha=.2)
    axis.set_axisbelow(True)
    figure.suptitle("CBS · transmission du scalaire en cache · essai rejeté", fontsize=16)
    figure.text(.5, .89, "Linux x86_64 · Clang 22 Release · CPU · mêmes scènes et quotas",
                ha="center", fontsize=11)
    figure.text(.5, .025, "Rouge : hausse rejetée par le garde initial · vert : baisse ou égalité",
                ha="center", fontsize=10)
    figure.tight_layout(rect=(0, .06, 1, .87))
    figure.savefig(args.output, dpi=160)
    plt.close(figure)


if __name__ == "__main__":
    main()
