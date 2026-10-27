"""Display native loop-start observations and complete retained journeys."""
import argparse
import json
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


def rows(path):
    return [json.loads(line) for line in path.read_text(encoding="utf-8").splitlines()]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("before", "after", "journeys", "output"):
        parser.add_argument("--" + name, type=Path, required=True)
    args = parser.parse_args()
    before, after, journeys = rows(args.before), rows(args.after), rows(args.journeys)
    scales = sorted({r["scale"] for r in before})
    reaches = sorted({r["look_ahead"] for r in before})
    assert len(before) == len(after) == len(scales) * len(reaches) == 16
    assert len(journeys) == 64
    fig, axes = plt.subplots(1, 3, figsize=(12, 4), layout="constrained")
    for axis, data, title in zip(axes[:2], (before, after), ("Avant : arrivées prématurées", "Après : arrivées prématurées")):
        values = np.asarray([[next(r["premature_arrival"] for r in data
                                  if r["scale"] == scale and r["look_ahead"] == reach)
                              for reach in reaches] for scale in scales])
        axis.imshow(values, cmap="RdYlGn_r", vmin=0, vmax=1)
        for y, x in np.ndindex(values.shape):
            axis.text(x, y, str(values[y, x]), ha="center", va="center")
        axis.set_title(f"{title}\n{int(values.sum())}/16 dès la première observation", fontsize=10)
    values = np.asarray([[sum(bool(r["arrived"] and r["valid"])
                              for r in journeys if r["scale"] == scale and r["look_ahead"] == reach)
                          for reach in reaches] for scale in scales])
    axes[2].imshow(values, cmap="RdYlGn", vmin=0, vmax=4)
    for y, x in np.ndindex(values.shape):
        axes[2].text(x, y, f"{values[y, x]}/4", ha="center", va="center")
    axes[2].set_title(f"Parcours retenus complets\n{int(values.sum())}/64 arrivées au repos", fontsize=10)
    for axis in axes:
        axis.set(xticks=range(len(reaches)), xticklabels=reaches,
                 yticks=range(len(scales)), yticklabels=scales,
                 xlabel="Look-ahead utilisateur (m)", ylabel="Échelle du chemin")
    fig.suptitle("Suivi natif Windows · boucle proche du départ", fontsize=14)
    fig.supxlabel("Vert : aucun départ sauté / quatre modes arrivés · Rouge : défaut observé\n"
                  "Linéaire, Hermite, Catmull–Rom, spline naturelle · espace libre retenu, prévision désactivée", fontsize=9)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(args.output, dpi=160)
    plt.close(fig)


if __name__ == "__main__":
    main()
