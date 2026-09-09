"""Plot the native ordered-loop regression capture and its controller measurements."""
import argparse
import json
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.collections import PolyCollection
import numpy as np


def render(directory, output):
    data = json.loads((directory / "motion-loop.json").read_text(encoding="utf-8"))
    environment = json.loads((directory / "environment.json").read_text(encoding="utf-8"))["label"]
    samples = data["samples"]
    if data["initial"]["arrived"] or not samples[-1]["arrived"]:
        raise ValueError("loop must start active and finish after ordered observations")
    arc = np.asarray([sample["arc"] for sample in samples])
    remaining = np.asarray([sample["remaining"] for sample in samples])
    consumed = data["length"] - remaining
    if any(sample["arrived"] and sample["arc"] < data["length"] - .3 for sample in samples):
        raise ValueError("loop arrived before its prefix was traversed")
    if np.any(np.diff(remaining) > .001) or np.any(np.abs(consumed - arc)[remaining > .3] >= .1):
        raise ValueError("captured progress diverges from the observed curve")
    points = np.asarray([data["source"][0], *[sample["position"] for sample in samples]])
    timings = np.asarray([sample["update_ms"] for sample in samples])
    background, ink, teal = "#f4f7fb", "#203246", "#00879a"
    plt.rcParams.update({"font.family": "DejaVu Sans", "font.size": 11})
    fig, (geometry, progress) = plt.subplots(1, 2, figsize=(16, 9), facecolor=background)
    fig.subplots_adjust(left=.07, right=.96, bottom=.32, top=.78, wspace=.3)
    fig.text(.06, .91, "Une boucle parcourue avant de valider l’arrivée", fontsize=25, weight="bold", color=ink)
    geometry.add_collection(PolyCollection([np.asarray(data["corridor"])[:, :2]],
        facecolor="#dde5ee", edgecolor="#60748b", alpha=.5, label="Corridor · surface retenue"))
    source = np.asarray(data["source"])
    geometry.plot(source[:, 0], source[:, 1], "--", color="#738499", label="Source · points du trajet")
    geometry.plot(points[:, 0], points[:, 1], color=teal, lw=2.5, label="Courbe · MotionPlan certifié")
    geometry.scatter(*points[0, :2], s=110, marker="*", color="#df9b36", zorder=5,
                     label="★ Départ et arrivée au même endroit")
    geometry.set(xlim=(-1, 5), ylim=(-1, 5), xlabel="X (m)", ylabel="Y (m)", title="Boucle Ground")
    geometry.set_aspect("equal")
    geometry.grid(color="#bbc9d9", alpha=.6)
    progress.plot(arc, arc, "--", color="#8494a8", lw=2, label="Attendu · distance observée sur la courbe")
    progress.plot(arc, consumed, color=teal, lw=2, label="Mesuré · progression du contrôleur")
    progress.set(xlabel="Distance observée sur la courbe (m)", ylabel="Distance consommée (m)",
                 title="Progression ordonnée", xlim=(0, data["length"]), ylim=(0, data["length"]))
    progress.grid(color="#bbc9d9", alpha=.6)
    fig.text(.08, .82, "Au départ : en cours     ·     Après parcours : arrivée validée", color=teal, weight="bold")
    fig.text(.08, .24, f'Longueur {data["length"]:.2f} m   ·   {len(samples)} observations   ·   '
             f'Construction {data["build_ms"]:.2f} ms', color=ink)
    fig.text(.55, .24, f'Suivi médian {np.median(timings):.3f} ms   ·   p95 {np.percentile(timings, 95):.3f} ms', color=ink)
    handles, labels = geometry.get_legend_handles_labels()
    other_handles, other_labels = progress.get_legend_handles_labels()
    fig.legend(handles + other_handles, labels + other_labels, loc="lower left",
               bbox_to_anchor=(.06, .06), frameon=False, fontsize=10, ncol=2, columnspacing=5)
    fig.text(.06, .018, environment, color="#61728a", fontsize=9)
    fig.savefig(output, dpi=160, facecolor=background)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    render(args.directory, args.output)
