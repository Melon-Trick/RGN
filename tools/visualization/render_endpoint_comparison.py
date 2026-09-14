"""Compare exact native action/connector endpoints before and after composition."""

import argparse
import json
import math
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D


def render(before, after, destination):
    captures = [json.loads(path.read_text(encoding="utf-8")) for path in (before, after)]
    keys = ("requested_landing", "requested_connector", "composed_landing", "composed_connector")
    if any(not math.isfinite(row[key]) for row in captures for key in keys):
        raise ValueError("Endpoint coordinates must be finite")
    if any(captures[0][key] != captures[1][key] for key in keys[:2]):
        raise ValueError("Both versions must receive identical endpoints")
    origin = captures[0]["requested_landing"]
    scale = 1_000_000
    coordinates = [(row[key] - origin) * scale for row in captures for key in keys]
    low, high = min(coordinates), max(coordinates)
    padding = max((high - low) * .2, 1)
    plt.rcParams.update({"font.family": "DejaVu Sans", "font.size": 12})
    fig, axes = plt.subplots(1, 2, figsize=(12, 5), facecolor="#f5f7fa")
    for ax, data, title, color in zip(axes, captures, ("Avant", "Après"), ("#bd6d16", "#007c91")):
        for y, name in enumerate(("landing", "connector")):
            expected = (data[f"requested_{name}"] - origin) * scale
            actual = (data[f"composed_{name}"] - origin) * scale
            ax.scatter(expected, y, marker="|", s=700, lw=2, c="#793bb3", zorder=3)
            ax.scatter(actual, y, marker="o", s=80, c=color, zorder=4)
            ax.plot([expected, actual], [y, y], color=color, lw=2)
            ax.annotate(f"Écart : {abs(actual - expected):.2f} µm", (actual, y),
                        xytext=(0, 15), textcoords="offset points", ha="center")
        ax.set(xlim=(low-padding, high+padding), ylim=(-.45, 1.65),
               yticks=[0, 1], yticklabels=["Arrivée\nde l’action", "Extrémité\ndu connecteur"],
               xlabel="Décalage X depuis l’arrivée demandée (µm)", title=title)
        ax.grid(axis="x", alpha=.2)
        ax.spines[["top", "right"]].set_visible(False)
    fig.suptitle("Composition · conservation des positions", fontsize=22, weight="bold", y=.96)
    fig.legend(handles=[Line2D([], [], marker="|", color="#793bb3", ls="none", markersize=15,
                               label="Trait violet : position demandée"),
                        Line2D([], [], marker="o", color="#52637a", ls="none",
                               label="Point : position réellement renvoyée")],
               loc="lower center", ncol=2, frameon=False, bbox_to_anchor=(.5, .045))
    fig.text(.075, .025, "Release · WSL ARM64", fontsize=10, color="#52637a")
    fig.subplots_adjust(left=.13, right=.97, bottom=.26, top=.82, wspace=.48)
    destination.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(destination, dpi=160, facecolor=fig.get_facecolor())
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before", type=Path)
    parser.add_argument("after", type=Path)
    parser.add_argument("image", type=Path)
    args = parser.parse_args()
    render(args.before, args.after, args.image)
