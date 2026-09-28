"""Compare a native Ground sample with its retained detailed support triangle."""

import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.collections import PolyCollection
import numpy as np


def support(path, point):
    for cell in path["corridor"]:
        for triangle in cell["triangles"]:
            a, b, c = np.asarray(triangle, dtype=float)
            ab, ac, ap = b - a, c - a, point - a
            determinant = ab[0] * ac[1] - ab[1] * ac[0]
            if determinant == 0:
                continue
            u = (ap[0] * ac[1] - ap[1] * ac[0]) / determinant
            v = (ab[0] * ap[1] - ab[1] * ap[0]) / determinant
            # The JSON coordinates are rounded; native tests use the original floats.
            if min(u, v, 1 - u - v) >= -1e-5:
                yield abs(point[2] - (a[2] + u * ab[2] + v * ac[2])), triangle


def render(before, after, index, output):
    captures = [json.loads(Path(p).read_text(encoding="utf-8")) for p in (before, after)]
    if captures[0]["requested_endpoints"] != captures[1]["requested_endpoints"]:
        raise ValueError("Captures must use the same requested endpoints")
    points = [np.asarray(c["streamed"]["points"], dtype=float) for c in captures]
    measured = [min(support(c["streamed"], p[index]), key=lambda pair: pair[0])
                for c, p in zip(captures, points)]
    origin = points[1][index, :2]
    fig, (scene, error) = plt.subplots(1, 2, figsize=(11, 5),
                                      gridspec_kw={"width_ratios": [1.4, 1]},
                                      layout="constrained")
    fig.set_facecolor("#f5f7fa")
    triangles = [np.asarray(t)[:, :2] - origin
                 for cell in captures[1]["streamed"]["corridor"] for t in cell["triangles"]]
    scene.add_collection(PolyCollection(triangles, facecolor="#d7e5e7",
                                        edgecolor="#8fa1aa", linewidth=.5))
    for p, color, label in zip(points, ("#c46727", "#087e8b"), ("Avant", "Corrige")):
        scene.plot(*(p[max(0, index - 8):index + 9, :2] - origin).T,
                   color=color, label=label, linewidth=2)
    scene.scatter(0, 0, color="#26384a", marker="x", s=80, label="Point mesure", zorder=5)
    scene.set(xlim=(-2, 2), ylim=(-2, 2), xlabel="X local (m)", ylabel="Y local (m)",
              title="Undulating · trajet et triangles de support")
    scene.set_aspect("equal")
    scene.legend(loc="lower left")
    values = [m[0] * 1000 for m in measured]
    bars = error.bar(["Avant", "Corrige"], values, color=["#c46727", "#087e8b"])
    error.bar_label(bars, labels=[f"{v:.3f} mm" for v in values], padding=5)
    error.axhline(1, color="#72828c", linestyle="--", label="Tolerance du test : 1 mm")
    error.set(ylabel="Ecart absolu a la surface (mm)", ylim=(0, max(values) * 1.25),
              title=f"Hauteur du point {index}")
    error.legend(loc="upper right")
    output = Path(output)
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=160)
    plt.close(fig)
    return values


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before")
    parser.add_argument("after")
    parser.add_argument("output")
    parser.add_argument("--index", type=int, required=True)
    args = parser.parse_args()
    print(render(args.before, args.after, args.index, args.output))
