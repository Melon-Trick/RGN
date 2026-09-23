"""Draw route observation and deviation recovery from the native Engine test CSV."""
from __future__ import annotations
import argparse
import csv
from pathlib import Path
import matplotlib.pyplot as plt


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    with args.source.open(encoding="utf-8", newline="") as stream:
        rows = list(csv.DictReader(stream))
    fig, ax = plt.subplots(figsize=(10, 5), layout="constrained")
    for name, label, color, style in (
        ("initial", "Initial : chemin calculé", "#8593a4", "--"),
        ("host", "Hôte : positions observées", "#dc8b26", ":"),
        ("replanned", "Recalcul : départ après déviation", "#00899a", "-"),
    ):
        points = [r for r in rows if r["route"] == name]
        if not points:
            raise ValueError(f"Missing native evidence: {name}")
        ax.plot([float(p["x"]) for p in points], [float(p["y"]) for p in points],
                style, color=color, marker="o", label=label, linewidth=2.5)
    ax.set(title="noLocomotion — suivi et recalcul", xlabel="X (unités du monde)", ylabel="Y (unités du monde)")
    ax.set_aspect("equal", adjustable="datalim")
    ax.grid(alpha=.2)
    ax.legend(loc="upper left")
    args.output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(args.output, dpi=170)
    plt.close(fig)


if __name__ == "__main__":
    main()
