"""Compare admitted states and paid root preparation in private CBS replays."""
import argparse
import json
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


def render(source, output):
    data = json.loads(source.read_text(encoding="utf-8"))
    rows = data["large_catalogs"]
    labels = [row["label"] for row in rows]
    fig, axes = plt.subplots(2, 1, figsize=(10, 8.2), layout="constrained")
    x = np.arange(len(rows))
    width = .19
    policies = data.get("policies", [("control", "Production", "#507eaf"),
                                     ("contact", "Contacts actuels", "#ad81b4"),
                                     ("observed", "Supports observés", "#df9d49"),
                                     ("active", "Supports actifs", "#37a086")])
    for index, (key, label, color) in enumerate(policies):
        offset = (index - (len(policies) - 1) / 2) * width
        axes[0].bar(x + offset, [row[key]["nodes"] for row in rows], width,
                    color=color, label=label)
    axes[0].set_ylabel("États admis dans le quota")
    axes[0].set_title("CBS exact : états admis après préparation de la racine")
    axes[0].legend(ncol=2, frameon=False)
    for index, (key, label, color) in enumerate(policies[1:]):
        offset = (index - (len(policies) - 2) / 2) * .25
        axes[1].bar(x + offset, [row[key]["root_work"] for row in rows], .25,
                    color=color, label=label)
    axes[1].set_ylabel("Contrôles payés pour le probe racine")
    axes[1].set_ylim(0, 1_050_000)
    quota = axes[1].axhline(1_000_000, linestyle="--", color="#a94747",
                            label="Quota global")
    axes[1].legend(handles=[quota], loc="upper right", bbox_to_anchor=(1, .91),
                    frameon=False)
    axes[1].set_title("Sélection, supports, solveur de groupe et composition de borne")
    for ax in axes:
        ax.set_xticks(x, labels, rotation=20, ha="right")
        ax.grid(axis="y", alpha=.18)
        ax.set_axisbelow(True)
    fig.text(.5, -.015, data["figure_note"], ha="center", fontsize=9)
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=160, bbox_inches="tight")
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    render(args.source, args.output)
