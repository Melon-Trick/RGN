"""Render native C11/Java route observations without simulating body movement."""
import argparse
import csv
import json
import struct
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Circle


def read_rows(path, family="ground-parity"):
    rows = {}
    for fields in csv.reader(path.read_text(encoding="utf-8").splitlines()):
        if not fields or fields[0] != family:
            continue
        key = (float(fields[1]), *(int(v) for v in fields[2:5]))
        count = int(fields[10])
        coordinates = [float(v) for v in fields[11:]]
        if len(coordinates) != 3 * count or key in rows:
            raise ValueError("incomplete or duplicated native observation")
        rows[key] = {"points": list(zip(coordinates[::3], coordinates[1::3])),
                     "expanded": int(fields[9]), "pairs": int(fields[7])}
    return rows


def render(source, output, family="ground-parity", fixture=None):
    evidence = json.loads((source / "binding-parity.json").read_text(encoding="utf-8"))
    if not evidence["all_metrics_identical"] or not evidence["all_point_bits_identical"]:
        raise ValueError("requires qualified matching observations")
    c_rows = read_rows(source / "C-route-observations.csv", family)
    java_rows = read_rows(source / "Java-route-observations.csv", family)
    if len(c_rows) != evidence["cases"] or c_rows.keys() != java_rows.keys():
        raise ValueError("evidence and retained observations differ")
    names = ("LPA* inverse", "D* Lite", "Bellman–Ford")
    exclusions = []
    if fixture is not None:
        geometry = json.loads(fixture.read_text(encoding="utf-8"))
        mover = geometry["mover"]
        points = c_rows[(1., 0, 0, 0)]["points"]
        bits = lambda vector: b"".join(struct.pack("!f", value) for value in vector)
        if bits(mover["position"][:2]) != bits(points[0]) or bits(geometry["target"][:2]) != bits(points[-1]):
            raise ValueError("fixture must match the selected native scale/pose/endpoints")
        for body in geometry["obstacles"]:
            center = tuple(body["position"][k] + body["center_offset"][k] - mover["center_offset"][k]
                           for k in range(2))
            exclusions.append((center, body["radius"] + mover["radius"]))
    relative = []
    for algorithm in range(len(names)):
        points = c_rows[(1., 0, 0, algorithm)]["points"]
        center = tuple((a + b) / 2 for a, b in zip(points[0], points[-1]))
        relative.extend((x - center[0], y - center[1]) for x, y in points)
        for obstacle, radius in exclusions:
            relative.extend((obstacle[0] - center[0] + side * radius,
                             obstacle[1] - center[1] + side * radius) for side in (-1, 1))
    # All panels use one measured square extent, including every native waypoint.
    extent = max(abs(value) for point in relative for value in point) * 1.15
    extent = max(extent, .1)
    figure, axes = plt.subplots(1, 3, figsize=(13, 4.8))
    for algorithm, axis in enumerate(axes):
        key = (1., 0, 0, algorithm)
        row = c_rows[key]
        start, end = row["points"][0], row["points"][-1]
        origin = tuple((a + b) / 2 for a, b in zip(start, end))
        for index, (center, radius) in enumerate(exclusions):
            axis.add_patch(Circle((center[0] - origin[0], center[1] - origin[1]), radius,
                                  facecolor="#a9aeb8", edgecolor="#555c68", alpha=.35,
                                  label="Exclusion XY" if index == 0 else None))
        for values, marker, colour, label in (
                (row, "o-", "#176e95", "C11"),
                (java_rows[key], "x", "#d77b20", "Java FFM")):
            points = [(x - origin[0], y - origin[1]) for x, y in values["points"]]
            axis.plot(*zip(*points), marker, color=colour, label=label, markersize=7)
        axis.set(title=f"{names[algorithm]}\n{row['expanded']} expansions · {row['pairs']} paires",
                 xlabel="X relatif (m)", xlim=(-extent, extent), ylim=(-extent, extent))
        axis.set_aspect("equal", adjustable="box")
        axis.grid(alpha=.2)
    axes[0].set_ylabel("Y relatif (m)")
    handles, labels = axes[0].get_legend_handles_labels()
    figure.legend(handles, labels, loc="lower center", ncol=len(labels), bbox_to_anchor=(.5, .08))
    titles = {"neck-parity": "Passage étroit", "endpoint-parity": "Départ isolé"}
    title = titles.get(family, "Guidage stationnaire")
    figure.suptitle(f"{title} · mêmes propositions natives par C et Java", fontsize=15)
    figure.text(.5, .88,
                f"{evidence['cases']} configurations · {evidence['point_count']} points identiques bit à bit",
                ha="center")
    figure.text(.5, .06, "Projection XY des ancres · échelle 1, rotation 0, ordre 0 · trois stratégies CPU",
                ha="center", fontsize=9)
    disclaimer = "Graphe fini : aucune commande ou arrivée publiée · temps CPU non mesuré"
    if exclusions:
        disclaimer += " · disques sans réserves numériques"
    figure.text(.5, .025, disclaimer,
                ha="center", fontsize=9)
    figure.subplots_adjust(top=.76, bottom=.23, left=.06, right=.99, wspace=.2)
    figure.savefig(output, dpi=145)
    plt.close(figure)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--family", choices=("ground-parity", "neck-parity", "endpoint-parity"), default="ground-parity")
    parser.add_argument("--fixture", type=Path, help="Matching original sphere inputs, at scale 1 / pose 0")
    args = parser.parse_args()
    render(args.source, args.output, args.family, args.fixture)


if __name__ == "__main__":
    main()
