"""Plot controller derivatives captured by the native reservation execution regression."""

import argparse
import csv
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


def render(source, output, environment):
    with source.open(newline="", encoding="utf-8") as stream:
        rows = list(csv.DictReader(stream))
    if not rows:
        raise ValueError("Missing native execution samples")
    data = {key: np.array([float(row[key]) for row in rows]) for key in rows[0]}
    if not np.array_equal(data["speed"], data["reference_speed"]):
        raise ValueError("Reservation gate changed the reference controller speed")
    times = data["seconds"]
    acceleration = np.sqrt(sum(data[axis] ** 2 for axis in ("ax", "ay", "az")))
    jerk = np.sqrt(sum(data[axis] ** 2 for axis in ("jx", "jy", "jz")))
    background, ink, teal, orange = "#f4f7fa", "#203246", "#00879a", "#ce811e"
    fig, axes = plt.subplots(3, 1, figsize=(12, 9), sharex=True, facecolor=background)
    fig.subplots_adjust(top=.80, bottom=.12, left=.10, right=.96, hspace=.23)
    reference, = axes[0].plot(times, data["reference_speed"], color=orange, lw=3)
    measured, = axes[0].plot(times, data["speed"], color=teal, ls="--", lw=2)
    axes[0].set(ylabel="Vitesse (m/s)")
    axes[1].plot(times, acceleration, color=teal, lw=2)
    axes[1].set(ylabel="Accélération (m/s²)")
    axes[2].plot(times, jerk, color=teal, lw=2)
    axes[2].set(ylabel="Jerk (m/s³)", xlabel="Temps simulé (s)")
    for axis in axes:
        axis.set_xlim(0, times[-1])
        axis.set_ylim(bottom=0)
        axis.grid(alpha=.2)
    fig.text(.10, .945, "Vol · exécution sous réservation", color=ink, fontsize=24, weight="bold")
    fig.text(.10, .90, f"{len(rows)} pas validés · {times[-1]:.3f} s simulées · "
             f"vitesse maximale {data['speed'].max():.2f} m/s", color=ink, fontsize=12)
    fig.legend((reference, measured), ("Référence · contrôleur sans réservation",
                                     "Réservé · même commande après contrôle"),
               loc="upper left", bbox_to_anchor=(.09, .87), frameon=False, ncol=2)
    updates = data["update_us"]
    fig.text(.10, .042, f"Update médian {np.median(updates):.1f} µs · p95 "
             f"{np.percentile(updates, 95):.1f} µs · {environment}",
             color=ink, fontsize=11)
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=150, facecolor=background)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--environment", required=True, help="Actual platform and build configuration")
    args = parser.parse_args()
    render(args.input, args.output, args.environment)
