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
    args = parser.parse_args()
    if not np.isfinite(args.time_step) or args.time_step <= 0:
        parser.error("time step must be positive and finite")
    with args.trace.open(encoding="utf-8", newline="") as stream:
        rows = list(csv.DictReader(stream))
    data = np.asarray([[float(row[k]) for k in ("step", "x", "y", "z", "vx", "vy", "vz", "ax", "ay", "az")]
                       for row in rows])
    if len(data) < 2 or not np.isfinite(data).all():
        parser.error("expected at least two finite native samples")
    time = (data[:, 0] + 1) * args.time_step
    speed = np.linalg.norm(data[:, 4:7], axis=1)
    acceleration = np.linalg.norm(data[:, 7:10], axis=1)
    displacement = np.linalg.norm(data[:, 1:4] - data[0, 1:4], axis=1)
    fig, axes = plt.subplots(1, 3, figsize=(12, 4), constrained_layout=True)
    for axis, value, title, unit in zip(axes, (speed, acceleration, displacement),
                                        ("Vitesse", "Accélération", "Déplacement depuis le premier pas"),
                                        ("m/s", "m/s²", "m")):
        axis.plot(time, value, color="#147b78", label="Commande/position native")
        axis.set(title=title, xlabel="Temps (s)", ylabel=unit, xlim=(0, time[-1]))
        axis.grid(alpha=.2)
    fig.suptitle(f"Freinage sans cible visible · {len(rows)} pas natifs\n"
                 f"Dernier état : v={speed[-1]:.6g} m/s · a={acceleration[-1]:.6g} m/s²")
    fig.supxlabel("Vert : mesures du contrôleur et intégration native · aucune arrivée déclarée")
    args.output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(args.output, dpi=160)
    plt.close(fig)


if __name__ == "__main__":
    main()
