"""Render measured native brake/hold commands; this renderer does not simulate motion."""
import argparse
import csv
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--time-step", type=float, required=True)
    parser.add_argument("--title", default="Freinage sans cible visible")
    parser.add_argument("--note", default="Vert : mesures du contrôleur et intégration native · aucune arrivée déclarée")
    args = parser.parse_args()
    if not np.isfinite(args.time_step) or args.time_step <= 0:
        parser.error("time step must be positive and finite")
    with args.trace.open(encoding="utf-8", newline="") as stream:
        rows = list(csv.DictReader(stream))
    fields = ("step", "x", "y", "z", "vx", "vy", "vz", "ax", "ay", "az")
    has_jerk = all(k in rows[0] for k in ("jx", "jy", "jz")) if rows else False
    if has_jerk:
        fields += ("jx", "jy", "jz")
    data = np.asarray([[float(row[k]) for k in fields]
                       for row in rows])
    if len(data) < 2 or not np.isfinite(data).all():
        parser.error("expected at least two finite native samples")
    time = (data[:, 0] + 1) * args.time_step
    speed = np.linalg.norm(data[:, 4:7], axis=1)
    acceleration = np.linalg.norm(data[:, 7:10], axis=1)
    displacement = np.linalg.norm(data[:, 1:4] - data[0, 1:4], axis=1)
    series = [(speed, "Vitesse", "m/s"), (acceleration, "Accélération", "m/s²")]
    if has_jerk:
        series.append((np.linalg.norm(data[:, 10:13], axis=1), "Jerk exporté", "m/s³"))
    series.append((displacement, "Déplacement depuis le premier pas", "m"))
    fig, axes = plt.subplots(1, len(series), figsize=(4 * len(series), 4), constrained_layout=True)
    for axis, (value, title, unit) in zip(axes, series):
        axis.plot(time, value, color="#147b78", label="Commande/position native")
        axis.set(title=title, xlabel="Temps (s)", ylabel=unit, xlim=(0, time[-1]))
        axis.grid(alpha=.2)
    fig.suptitle(f"{args.title} · {len(rows)} pas natifs\n"
                 f"Dernier état : v={speed[-1]:.6g} m/s · a={acceleration[-1]:.6g} m/s²")
    fig.supxlabel(args.note)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(args.output, dpi=160)
    plt.close(fig)


if __name__ == "__main__":
    main()
