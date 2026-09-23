#!/usr/bin/env python3
"""Plot an explicitly selected native CBS schedule; never computes or repairs a route."""
from __future__ import annotations

import argparse
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.ticker import MaxNLocator
import numpy as np


def render(source: Path, output: Path, phase: int, case: int) -> None:
    data = np.atleast_1d(np.genfromtxt(source, delimiter=",", names=True))
    rows = data[(data["phase"] == phase) & (data["case"] == case)]
    if not len(rows) or np.any(rows["status"] != 0):
        raise ValueError("Selected native case has no accepted schedule")
    fig = plt.figure(figsize=(13, 7), layout="constrained", facecolor="#f4f7fa")
    space = fig.add_subplot(121, projection="3d")
    progress = fig.add_subplot(122)
    for agent, color in zip(sorted(set(rows["agent"])), ("#db8117", "#068c9b"), strict=True):
        route = rows[rows["agent"] == agent]
        time = route["time"]
        xyz = np.column_stack([route[axis] for axis in ("x", "y", "z")])
        if np.any(np.diff(time) <= 0):
            raise ValueError("Native schedule times are not increasing")
        travel = np.r_[0, np.cumsum(np.linalg.norm(np.diff(xyz, axis=0), axis=1))]
        label = f"Agent {int(agent)} · arrivée {route['arrival'][0]:.2f} s"
        space.plot(*xyz.T, color=color, lw=2.5)
        space.scatter(*xyz[0], color=color, s=45, marker="o")
        space.scatter(*xyz[-1], color=color, s=85, marker="*")
        progress.plot(time, travel, color=color, lw=2.5, label=label)
    # Equal physical spans keep thin/vertical scenes readable without distorting scale.
    half_span = max(max(np.ptp(rows[axis]) for axis in ("x", "y", "z")), 1e-6) * .6
    for name, axis in zip(("x", "y", "z"), (space.xaxis, space.yaxis, space.zaxis)):
        center = (np.min(rows[name]) + np.max(rows[name])) / 2
        getattr(space, f"set_{name}lim")(center - half_span, center + half_span)
        axis.set_major_locator(MaxNLocator(3))
        axis.get_major_formatter().set_useOffset(False)
    space.set_box_aspect((1, 1, 1))
    space.set(xlabel="X (m)", ylabel="Y (m)", zlabel="Z (m)", title="Trajets 3D · proportions réelles")
    space.view_init(elev=38, azim=-55)
    progress.set(xlabel="Temps simulé (s)", ylabel="Distance parcourue (m)",
                 title="Paliers horizontaux : attente ou maintien à l’arrivée")
    progress.grid(alpha=.2)
    progress.legend(fontsize=10)
    measured = (f" · calcul {rows['solve_ms'][0]:.2f} ms"
                if "solve_ms" in rows.dtype.names else "")
    fig.suptitle(f"CBS natif · {source.stem.removeprefix('mapf-')} · cas {case} · "
                 f"{'après édition' if phase else 'avant édition'}\n"
                 f"{int(rows['conflicts'][0])} conflits traités · "
                 f"{int(rows['expansions'][0])} états explorés{measured}", fontsize=15)
    fig.supxlabel("Couleurs : agents distincts · rond : départ · étoile : destination", fontsize=10)
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=150)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--phase", type=int, choices=(0, 1), required=True)
    parser.add_argument("--case", type=int, required=True)
    args = parser.parse_args()
    render(args.source, args.output, args.phase, args.case)
