"""Render the retained native runner reports with the repository's shared renderer."""

import gzip
import json
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[3] / "tools/visualization"))
from render_editor_campaign import draw
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D


def main():
    fig = plt.figure(figsize=(16, 7), facecolor="#f4f6f8")
    for index, (name, title) in enumerate([
        ("before", "Avant · saut de 4,17 m refusé"),
        ("after-forward", "Après · saut de 3,71 m et arrivée"),
    ]):
        with gzip.open(HERE / (name + ".json.gz"), "rt", encoding="utf-8") as stream:
            report = json.load(stream)
        ax = fig.add_subplot(1, 2, index + 1, projection="3d")
        draw(ax, report)
        ax.set(xlim=(-7, 7), ylim=(-4, 4), zlim=(-1, 3.5), title=title)
        ax.set_box_aspect((14, 8, 4.5))
        agent = report["agents"][0]
        fig.text(.26 + index * .48, .09,
                 f"Portée 4 m · Calcul {agent['query_ms']:.2f} ms · "
                 f"{agent['completed_actions']} saut exécuté", ha="center", fontsize=11)
    fig.legend(handles=[Line2D([], [], color=color, lw=3, label=label)
                        for color, label in [("#718496", "Terrain source"),
                                             ("#18bca4", "Corridor navigable"),
                                             ("#108ac2", "Trajet calculé"),
                                             ("#ea9028", "Trajet exécuté")]],
               loc="lower center", ncol=4, frameon=False)
    fig.subplots_adjust(left=.02, right=.97, top=.95, bottom=.14, wspace=.05)
    fig.savefig(HERE / "jump.png", dpi=140)
    plt.close(fig)


if __name__ == "__main__":
    main()
