"""Render actual terminal applications from the native Lab contract's stdout."""

import argparse
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Circle
import numpy as np


def fields(line):
    return {key: float(value) for key, value in (item.split("=", 1) for item in line.split()[1:])}


def read(source):
    journeys = []
    variant = None
    for line in source.read_text(encoding="utf8").splitlines():
        if line.startswith("ground_terminal_case "):
            variant = fields(line)
        elif line.startswith("ground_terminal_apply_source "):
            journeys.append({"variant": variant, "source": fields(line), "steps": []})
        elif line.startswith("ground_terminal_applied "):
            step = fields(line)
            if not journeys or step["index"] != len(journeys[-1]["steps"]):
                raise ValueError("Native physical receipt sequence is incomplete or unordered")
            journeys[-1]["steps"].append(step)
    if not journeys or any(len(j["steps"]) != j["source"]["count"] for j in journeys):
        raise ValueError("Need complete native terminal application traces")
    return journeys


def render(source, destination):
    journeys = read(source)
    figure, (geometry, speeds) = plt.subplots(1, 2, figsize=(11, 4.5))
    scales = sorted({j["variant"]["scale"] for j in journeys})
    colors = {scale: plt.get_cmap("viridis")(i / max(1, len(scales) - 1)) for i, scale in enumerate(scales)}
    seen = set()
    for journey in journeys:
        start = journey["source"]
        origin = np.array([start[k] for k in ("x", "y", "z")])
        endpoint = np.array([start[k] for k in ("ex", "ey", "ez")])
        positions = np.array([[step[k] for k in ("x", "y", "z")] for step in journey["steps"]])
        velocities = np.array([[step[k] for k in ("vx", "vy", "vz")] for step in journey["steps"]])
        direction = endpoint[:2] - origin[:2]
        direction /= np.linalg.norm(direction)
        progress = (positions[:, :2] - origin[:2]) @ direction / start["tolerance"]
        height = (positions[:, 2] - origin[2]) / start["tolerance"]
        scale = journey["variant"]["scale"]
        label = f"Échelle {scale:g}" if scale not in seen else None
        geometry.plot(np.r_[0, progress], np.r_[0, height], color=colors[scale], alpha=.7, label=label)
        geometry.scatter(progress[-1], height[-1], color=colors[scale], marker="s", s=20)
        time = (np.arange(len(velocities)) + 1) * start["interval"]
        speeds.plot(time, np.linalg.norm(velocities, axis=1) / start["maximum_speed"], color=colors[scale], alpha=.7)
        if scale not in seen:
            center = (np.linalg.norm(endpoint[:2] - origin[:2]), endpoint[2] - origin[2])
            center = np.array(center) / start["tolerance"]
            geometry.add_patch(Circle(center, 1, fill=False, color="#64748b", linestyle="--"))
            geometry.scatter(*center, color="#64748b", marker="+", label="But résolu" if not seen else None)
        seen.add(scale)
    geometry.scatter(0, 0, color="#111827", marker="x", label="Départ réel")
    geometry.set(xlabel="Avance / rayon d’arrivée", ylabel="Hauteur / rayon d’arrivée",
                 xlim=(-.15, 1.25), ylim=(-.2, .65), title="Corps réel · carré = repos final")
    geometry.set_aspect("equal")
    geometry.legend(fontsize=8)
    speeds.set(xlabel="Temps d’application (s)", ylabel="Vitesse réelle / limite utilisateur",
               title="Vitesse observée jusqu’au repos")
    speeds.axhline(0, color="#64748b", linewidth=.6)
    for axis in (geometry, speeds):
        axis.grid(alpha=.2)
    figure.suptitle(f"{len(journeys)} trajets physiques · pointillés = projection de la région résolue")
    figure.tight_layout()
    figure.savefig(destination, dpi=150)
    plt.close(figure)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path)
    arguments = parser.parse_args()
    render(arguments.source, arguments.destination)
