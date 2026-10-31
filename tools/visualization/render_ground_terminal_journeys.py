"""Render complete observed round trips and all outcomes of a native Lab matrix."""

import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np

from ground_terminal_journey_data import read_completed


def outcomes(path):
    rows = json.loads(path.read_text())
    completed = sum(row["metrics"]["returning"] == "1" for row in rows)
    outward = sum(row["metrics"]["outward"] == "1" for row in rows)
    return [completed, outward - completed, len(rows) - outward]


def render(source, legacy, destination):
    journeys = read_completed(source)
    figure, (progress, speeds, totals) = plt.subplots(1, 3, figsize=(14, 4.7),
                                                     gridspec_kw={"width_ratios": [1.2, 1.2, .8]})
    scales = sorted({float(j["configuration"]["scale"]) for j in journeys})
    colors = {scale: plt.get_cmap("viridis")(i / max(1, len(scales) - 1)) for i, scale in enumerate(scales)}
    seen = set()
    for journey in journeys:
        scale = float(journey["configuration"]["scale"])
        positions = np.array([frame["position"] for frame in journey["frames"]])
        velocities = np.array([frame["velocity"] for frame in journey["frames"]])
        direction = np.array(journey["destinations"][0][:2]) - positions[0, :2]
        direction /= np.linalg.norm(direction)
        advance = (positions[:, :2] - positions[0, :2]) @ direction / scale
        label = f"Échelle {scale:g}" if scale not in seen else None
        progress.plot(advance, color=colors[scale], alpha=.65, label=label)
        speeds.plot(np.linalg.norm(velocities, axis=1) / scale, color=colors[scale], alpha=.65)
        seen.add(scale)
    progress.set(xlabel="Frame physique", ylabel="Avance projetée / échelle",
                 title=f"{len(journeys)} allers-retours observés")
    progress.legend(fontsize=8)
    speeds.set(xlabel="Frame physique", ylabel="Vitesse réelle / échelle", title="Repos aux deux arrivées")
    labels = ["Aller-retour", "Aller seul", "Aucun aller"]
    palette = ["#00897b", "#f9a825", "#94a3b8"]
    values = np.array([outcomes(legacy), outcomes(source / "results.json")])
    bottom = np.zeros(2)
    for i, label in enumerate(labels):
        totals.bar([0, 1], values[:, i], bottom=bottom, color=palette[i], label=label)
        for x in range(2):
            if values[x, i]:
                totals.text(x, bottom[x] + values[x, i] / 2, str(values[x, i]), ha="center", va="center")
        bottom += values[:, i]
    totals.set(xticks=[0, 1], xticklabels=["Historique", "Composé"], ylabel="Cas", title="Mêmes 48 situations")
    totals.legend(fontsize=8, loc="upper center", bbox_to_anchor=(.5, -.13))
    for axis in (progress, speeds):
        axis.grid(alpha=.2)
    figure.suptitle("Ground privé · limites conservées · observations natives, sans trajectoire synthétique")
    figure.tight_layout()
    figure.savefig(destination, dpi=150)
    plt.close(figure)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("legacy", type=Path)
    parser.add_argument("destination", type=Path)
    arguments = parser.parse_args()
    render(arguments.source, arguments.legacy, arguments.destination)
