"""Render recorded native queue choices; never predict or classify navigation."""

import argparse
import csv
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("observations", type=Path)
    parser.add_argument("qualification", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--configuration", required=True)
    args = parser.parse_args()
    qualification = json.loads(args.qualification.read_text(encoding="utf-8"))
    if not qualification["passed"]:
        raise ValueError("Unqualified native observation join")
    selected = qualification["selected_actors"]
    with args.observations.open(encoding="utf-8", newline="") as source:
        rows = [row for row in csv.DictReader(source) if int(row["actor"]) in selected]
    if any(row["ambiguous_tracking_intent"] != "False"
           or row["selected_step_matches_native_observation"] != "True" for row in rows):
        raise ValueError("Ambiguous metadata or unapplied command in selected observations")
    groups = [[row for row in rows if int(row["actor"]) == actor] for actor in selected]
    if any(not group for group in groups):
        raise ValueError("Missing selected actor")
    fig, axes = plt.subplots(2, 1, figsize=(11, 7), sharex=True, constrained_layout=True)
    for group in groups:
        seconds = [float(row["seconds"]) for row in group]
        label = group[0]["name"]
        axes[0].plot(seconds, [float(row["selected_speed"]) for row in group], label=label)
        axes[1].plot(seconds, [float(row["target_distance"]) for row in group], label=label)
    for axis in axes:
        axis.axvline(qualification["native_failure"]["seconds"], color="#9d302c",
                     linestyle="--", label="Alerte native")
        axis.grid(alpha=.2)
        axis.legend(loc="upper right", fontsize=8)
    axes[0].set(ylabel="Vitesse sélectionnée (m/s)", ylim=(0, None))
    axes[1].set(ylabel="Distance à la cible courante (m)", yscale="log", xlabel="Temps natif (s)")
    endings = [group[-1] for group in groups]
    details = "; ".join(f"{row['name']} : {float(row['target_distance'])*1000:.3f} mm, "
                        f"{float(row['selected_speed']):.5f} m/s" for row in endings)
    fig.suptitle("File locale : commandes appliquées et cibles de suivi")
    fig.supxlabel(args.configuration + "\nDernières observations : " + details
                  + "\nCible courante ≠ destination finale. Distance : axe logarithmique. "
                  "Aucun verdict recalculé.", fontsize=8)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(args.output, dpi=150)
    plt.close(fig)


if __name__ == "__main__":
    main()
