"""Render native relative-departure contact components and their source paths."""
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
    data = json.loads(args.source.read_text(encoding="utf-8"))
    figure, (paths, bands) = plt.subplots(1, 2, figsize=(11, 4.8))
    for route, color in zip(data["routes"], ("#367db2", "#ae6b27")):
        points = route["points"]
        paths.plot([p[0] for p in points], [p[1] for p in points],
                   "o-", color=color, label=route["label"], markersize=4)
    paths.set_aspect("equal", adjustable="box")
    paths.set_xlabel("x (m)")
    paths.set_ylabel("y (m)")
    paths.set_title("Projection des trajectoires natives")
    paths.legend()
    ticks = data["relative_ticks"]
    hits = data["contact"]
    bands.scatter(ticks, [int(hit) for hit in hits],
                  c=["#bd4558" if hit else "#26845a" for hit in hits], s=15)
    for lower, upper in data["components"]:
        bands.axvspan(lower, upper, color="#bd4558", alpha=.12)
        bands.annotate(f"[{lower}, {upper}]", ((lower + upper) / 2, 1),
                       xytext=(0, 13), textcoords="offset points", ha="center")
    bands.set_ylim(-.2, 1.55)
    bands.set_xlim(min(ticks), max(ticks))
    bands.set_yticks([0, 1], ["Sûr", "Conflit"])
    bands.set_xlabel("Départ relatif (ticks)")
    bands.set_title("Composantes certifiées séparées")
    for axis in (paths, bands):
        axis.grid(alpha=.2)
        axis.set_axisbelow(True)
    figure.suptitle("CBS · plusieurs segments, plusieurs bandes", fontsize=15)
    figure.text(.5, .025,
                f"Oracle continu natif · quantum {data['quantum']} s · rayon cumulé {data['radius']} m · "
                "rouge : conflit · vert : sûr · hôte non simulé",
                ha="center", fontsize=9)
    figure.tight_layout(rect=(0, .06, 1, .91))
    figure.savefig(args.output, dpi=160)
    plt.close(figure)


if __name__ == "__main__":
    main()
