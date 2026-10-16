"""Render measured arrival times and swept sphere separation from binding replays."""
import argparse
import json
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt


def render(source, output):
    data = json.loads(source.read_text(encoding="utf-8"))
    rows = data["cases"]
    ports = ("native", "C", "Java")
    if not rows or any(not row["identical"] or set(row["ports"]) != set(ports) for row in rows):
        raise ValueError("expected complete, identical native/C/Java observations")
    figure, axes = plt.subplots(2, 1, figsize=(12, 7), sharex=True, facecolor="#f4f7fa")
    for port, colour, offset in zip(ports, ("#175b91", "#ce8a12", "#0c9989"), (-.16, 0, .16)):
        x = [row["id"] + offset for row in rows]
        axes[0].scatter(x, [row["ports"][port]["frames"] * data["time_step_seconds"] for row in rows],
                        s=17, label={"native": "C++", "C": "C11", "Java": "Java FFM"}[port], color=colour)
        axes[1].scatter(x, [row["ports"][port]["minimum_gap_metres"] for row in rows], s=17, color=colour)
    axes[0].set(ylabel="Arrivée (s simulées)", ylim=(0, 60))
    axes[1].set(ylabel="Séparation balayée min. (m)", xlabel="Configuration du corpus partagé")
    axes[1].axhline(0, linestyle="--", color="#ad4552", linewidth=1)
    axes[1].set_ylim(bottom=-.01)
    for axis in axes:
        axis.grid(alpha=.18)
        axis.spines[["top", "right"]].set_visible(False)
    axes[0].legend(frameon=False, ncol=3, loc="upper right")
    figure.suptitle("Capsules réservées · mêmes observations sur trois interfaces", fontsize=16)
    figure.text(.5, .93, f"{len(rows)} configurations · quatre agents · Windows · observation 60 s", ha="center")
    figure.text(.5, .025, "Séparation des sphères englobantes sur chaque pas linéaire ; aucune physique hôte externe simulée",
                ha="center", fontsize=9)
    figure.subplots_adjust(top=.87, bottom=.12, hspace=.15, left=.09, right=.98)
    figure.savefig(output, dpi=140, facecolor=figure.get_facecolor())
    plt.close(figure)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    render(args.source, args.output)


if __name__ == "__main__":
    main()
