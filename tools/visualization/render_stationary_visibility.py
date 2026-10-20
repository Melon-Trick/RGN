"""Plot retained native stationary-visibility work and certified route waypoints."""
import argparse
import csv
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Circle


def observations(source, policy):
    rows = []
    for line in (source / (policy + ".log")).read_text(encoding="utf-8").splitlines():
        values = dict(token.split("=", 1) for token in line.split())
        rows.append({key: int(value) for key, value in values.items()})
    if not rows or any(row["status"] != 0 or row["written"] < 2 for row in rows):
        raise ValueError("requires successful native routes, not synthetic paths")
    return rows


def render(source, output):
    proof = json.loads((source / "qualification.json").read_text(encoding="utf-8"))
    if not proof["passed"] or proof["native_object_substitution"]:
        raise ValueError("requires completed stock-SDK observations")
    policies = ("materialized", "deferred")
    labels = ("Matérialisée", "Différée explicite")
    colors = ("#a54b32", "#176e95")
    data = [observations(source, policy) for policy in policies]
    bodies = [row["bodies"] for row in data[0]]
    if bodies != [row["bodies"] for row in data[1]]:
        raise ValueError("requires the same obstacle counts under both policies")
    fig, axes = plt.subplots(2, 2, figsize=(12, 8.5))
    for axis, field, title in zip(axes.flat, ("pairs", "broad", "expanded"),
                                  ("Paires étroites", "Visites larges", "Expansions")):
        for rows, label, color in zip(data, labels, colors):
            axis.plot(bodies, [row[field] for row in rows], "o-", color=color, label=label)
        axis.set(title=title, xlabel="Obstacles observés", xticks=bodies, yscale="log")
        axis.grid(alpha=.2)
        axis.legend()
    axis = axes[1, 1]
    geometry = []
    for policy in policies:
        with (source / (policy + ".csv")).open(encoding="utf-8", newline="") as stream:
            geometry.append(list(csv.DictReader(stream)))
    fixed = [[row for row in rows if row["kind"] != "route"] for rows in geometry]
    if fixed[0] != fixed[1]:
        raise ValueError("native geometry differs between policy observations")
    paths = [[(float(row["x"]), float(row["y"])) for row in rows if row["kind"] == "route"]
             for rows in geometry]
    if any(len(path) != data[i][-1]["written"] for i, path in enumerate(paths)):
        raise ValueError("native route and resource records disagree")
    mover = next(row for row in geometry[0] if row["kind"] == "mover")
    radius = float(mover["radius"])
    points = [point for path in paths for point in path]
    pad = max(max(x for x, _ in points) - min(x for x, _ in points),
              max(y for _, y in points) - min(y for _, y in points)) * .15
    lower = (min(x for x, _ in points) - pad, min(y for _, y in points) - pad)
    upper = (max(x for x, _ in points) + pad, max(y for _, y in points) + pad)
    outside = 0
    for row in geometry[0]:
        if row["kind"] != "body":
            continue
        center = float(row["x"]), float(row["y"])
        extent = float(row["radius"]) + radius
        if (center[0] + extent < lower[0] or center[0] - extent > upper[0]
                or center[1] + extent < lower[1] or center[1] - extent > upper[1]):
            outside += 1
        axis.add_patch(Circle(center, extent, facecolor="#b9bec4", edgecolor="#555c68", alpha=.5))
    for path, label, color, style in zip(paths, labels, colors, ("o-", "x--")):
        axis.plot(*zip(*path), style, color=color, label=label, markersize=6)
    axis.set(title=f"Cordes natives · {bodies[-1]} obstacles\n{outside} corps hors du cadrage local",
             xlabel="X (m)", ylabel="Y (m)", xlim=(lower[0], upper[0]), ylim=(lower[1], upper[1]))
    axis.set_aspect("equal", adjustable="box")
    axis.grid(alpha=.2)
    axis.legend()
    fig.suptitle("Guidance stationnaire : compromis géométrie / recherche", fontsize=15)
    fig.text(.5, .015,
             "Même fixture et plafonds ; politiques explicitement différentes. Gris : exclusion corps + rayon mobile.\n"
             "Observations natives finies ; aucun gain CPU ni résultat de foule déduit du dessin.",
             ha="center", fontsize=9)
    fig.tight_layout(rect=(0, .055, 1, .95))
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=150)
    plt.close(fig)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    render(args.source, args.output)


if __name__ == "__main__":
    main()
