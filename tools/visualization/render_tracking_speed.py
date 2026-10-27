"""Plot measured native command velocities; never run navigation in Python."""
import argparse
import csv
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np

DEFAULT_TITLE = "Suivi discret · une cible mobile n'est pas un arrêt"
DEFAULT_SPEED_LABEL = "Limite utilisateur"


def render(source, output, maximum_speed, configuration, title=DEFAULT_TITLE,
           speed_reference_label=DEFAULT_SPEED_LABEL):
    groups = {}
    with source.open(encoding="utf-8", newline="") as stream:
        for row in csv.DictReader(stream):
            groups.setdefault((row["case"], row["phase"]), []).append(row)
    cases = sorted({case for case, _ in groups})
    if not cases or set(groups) != {(case, phase) for case in cases
                                   for phase in ("reference", "candidate")}:
        raise ValueError("Each measured case needs reference and candidate traces")
    if not np.isfinite(maximum_speed) or maximum_speed <= 0:
        raise ValueError("Expected the actual fixture's positive speed limit")
    series = {}
    for key, rows in groups.items():
        if [int(r["frame"]) for r in rows] != list(range(len(rows))):
            raise ValueError("Incomplete native frame sequence")
        steps = np.asarray([float(r["dt"]) for r in rows])
        velocities = np.asarray([[float(r[c]) for c in ("vx", "vy", "vz")] for r in rows])
        if not np.isfinite(velocities).all() or not np.isfinite(steps).all() or np.any(steps <= 0):
            raise ValueError("Non-finite native data or invalid cadence")
        series[key] = (np.cumsum(steps), np.linalg.norm(velocities, axis=1))
    duration = max(t[-1] for t, _ in series.values())
    ceiling = max(maximum_speed, max(v.max() for _, v in series.values())) * 1.05
    columns = min(2, len(cases))
    rows = (len(cases) + columns - 1) // columns
    fig, axes = plt.subplots(rows, columns, figsize=(13, 4.7 * rows),
                             squeeze=False, layout="constrained")
    for axis, case in zip(axes.flat, cases):
        for phase, color, label in (("reference", "#d88623", "Avant"),
                                    ("candidate", "#07899b", "Après")):
            time, speed = series[case, phase]
            axis.plot(time, speed, color=color, linestyle="--" if phase == "reference" else "-",
                      label=f"{label} · {len(time)} pas · {time[-1]:.2f} s")
            if phase == "reference":
                axis.scatter(time[-1], speed[-1], marker="x", color=color, zorder=4)
        axis.axhline(maximum_speed, color="#7b8791", linestyle=":", label=speed_reference_label)
        axis.set(title=case, xlabel="Temps physique (s)", ylabel="Vitesse observée (m/s)",
                 xlim=(0, duration * 1.03), ylim=(0, ceiling))
        axis.grid(alpha=.2)
        axis.legend(fontsize=9)
    for axis in list(axes.flat)[len(cases):]:
        axis.set_visible(False)
    fig.suptitle(title, fontsize=17)
    fig.supxlabel(configuration, fontsize=10)
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=150)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--maximum-speed", type=float, required=True)
    parser.add_argument("--configuration", required=True)
    parser.add_argument("--title", default=DEFAULT_TITLE)
    parser.add_argument("--speed-reference-label", default=DEFAULT_SPEED_LABEL)
    args = parser.parse_args()
    render(args.source, args.output, args.maximum_speed, args.configuration,
           args.title, args.speed_reference_label)
