"""Render a two-body native initial-admission witness, with unchanged input read-sets.

Inputs are reference/candidate JSON from the public C++ preparation/admission port:
time_step, radius, requested_velocity, input_preference_at_admission,
preparation_status/status/admission and complete before/after/fixed_before/fixed_after
MovementState objects. This renderer checks that inputs agree and the fixed body
does not move. It visualizes measured velocities and positions, not a new collision
certificate or a claim of general routing progress.
"""
import argparse
import json
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Circle
import numpy as np


def render(reference: Path, candidate: Path, output: Path):
    before, after = [json.loads(path.read_text(encoding="utf-8")) for path in (reference, candidate)]
    for key in ("time_step", "radius", "requested_velocity", "before", "fixed_before"):
        if before[key] != after[key]:
            raise ValueError(f"witness inputs differ: {key}")
    for row in (before, after):
        if row["fixed_before"] != row["fixed_after"]:
            raise ValueError("fixed body changed")
        if row["input_preference_at_admission"] != row["requested_velocity"]:
            raise ValueError("input preference was changed before admission")
        if row["preparation_status"] != 1:
            raise ValueError("expected a successful native private forecast")
    if (before["status"], before["admission"], after["status"], after["admission"]) != (4, 0, 1, 2):
        raise ValueError("expected stale refusal then explicit forecast admission")
    vectors = np.asarray([after["requested_velocity"], after["after"]["velocity"]], dtype=float)
    if vectors.shape != (2, 3) or not np.isfinite(vectors).all():
        raise ValueError("expected finite XYZ velocities")
    figure, axes = plt.subplots(1, 3, figsize=(12, 4))
    radius = after["radius"]
    centres = np.asarray([after["before"]["position"], after["fixed_before"]["position"]])
    if radius <= 0 or centres.shape != (2, 3) or not np.isfinite(centres).all():
        raise ValueError("expected positive body radius and complete finite positions")
    for centre, color, label in zip(centres, ("#1877ad", "#7d8791"), ("Mobile", "Fixe")):
        axes[0].add_patch(Circle(centre[:2], radius, facecolor=color, alpha=.4, label=label))
        axes[0].plot(*centre[:2], ".", color=color)
    padding = radius * 1.3
    axes[0].set(xlim=(centres[:, 0].min()-padding, centres[:, 0].max()+padding),
                ylim=(centres[:, 1].min()-padding, centres[:, 1].max()+padding),
                title="Même observation initiale", xlabel="X (m)", ylabel="Y (m)")
    axes[0].set_aspect("equal")
    axes[0].legend(fontsize=8)
    coordinates = np.arange(3)
    axes[1].bar(coordinates-.18, vectors[0], width=.36, color="#bd554c", label="Entrée demandée")
    axes[1].bar(coordinates+.18, vectors[1], width=.36, color="#1877ad", label="Sortie certifiée")
    axes[1].set(xticks=coordinates, xticklabels=["X", "Y", "Z"], ylabel="Vitesse (m/s)",
                title="Une correction n'est pas une entrée périmée")
    axes[1].legend(fontsize=8)
    distances = [np.linalg.norm(np.asarray(row["after"]["position"])-row["before"]["position"])*1000
                 for row in (before, after)]
    axes[2].bar(["Référence\nstale", "Candidat\nforecast"], distances, color=["#bd554c", "#1877ad"])
    axes[2].set(ylabel="Déplacement publié (mm)", title="Publication physique d'un pas")
    for index, distance in enumerate(distances):
        axes[2].text(index, distance, f"{distance:.6f}", ha="center", va="bottom", fontsize=8)
    axes[2].set_ylim(0, max(distances)*1.2)
    for axis in axes:
        axis.grid(alpha=.15)
    figure.suptitle(f"Prévisions réussies · voisin fixe inchangé · pas {after['time_step']*1000:.6f} ms", fontsize=11)
    figure.tight_layout()
    output.parent.mkdir(parents=True, exist_ok=True)
    figure.savefig(output, dpi=160)
    plt.close(figure)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    render(args.reference, args.candidate, args.output)


if __name__ == "__main__":
    main()
