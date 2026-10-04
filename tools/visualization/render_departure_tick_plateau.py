"""Render representable arrivals measured by the native departure regression."""
import argparse
import json
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt


def render(source, output):
    data = json.loads(source.read_text(encoding="utf-8"))
    rows = data["rows"]
    measured = data["measured"]
    ticks = [int(row["tick"]) for row in rows]
    arrivals = [float(row["arrival_delta"]) for row in rows]
    thresholds = [float(row["threshold_delta"]) for row in rows]
    if not ticks or measured["after_tick"] >= measured["before_tick"]:
        raise ValueError("expected retained native regression with an earlier canonical tick")
    figure, axis = plt.subplots(figsize=(11, 6), facecolor="#f4f7fa")
    axis.step(ticks, arrivals, where="post", color="#377ca8", label="Arrivée mesurée", linewidth=2)
    axis.plot(ticks, thresholds, color="#718496", linestyle="--", label="Seuil de temps")
    axis.axvline(measured["before_tick"], color="#d3414f", label=f"Ancien : {measured['before_tick']}")
    axis.axvline(measured["after_tick"], color="#138b88", label=f"Premier valide : {measured['after_tick']}")
    axis.set(xlabel="Tick de départ", ylabel="Arrivée − horloge (s)",
             xlim=(min(ticks), max(ticks)), ylim=(min(arrivals) - 1, max(arrivals) + 1))
    axis.spines[["top", "right"]].set_visible(False)
    axis.grid(alpha=.18)
    axis.legend(loc="upper left", frameon=False)
    figure.suptitle("Départs · préserver le premier tick à arrivée égale", fontsize=17)
    figure.text(.5, .91, f"Horloge {data['base_seconds']:.0e} s · quantum {data['quantum_seconds']} s · plafond {data['cap']} ticks", ha="center")
    figure.text(.5, .06, "Route 1 après route 0 : l’égalité de temps reste admissible dans l’ordre canonique", ha="center")
    figure.text(.5, .02, f"Travail admis : ancien {measured['before_work']} · corrigé {measured['after_work']} · scan conservateur entièrement payé", ha="center")
    figure.subplots_adjust(top=.83, bottom=.19, left=.1, right=.97)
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
