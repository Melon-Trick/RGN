"""Show measured crowd stop times, preserving failed runs as explicit crosses."""
import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    rows = json.loads(args.input.read_text(encoding="utf-8"))
    rows = [row for row in rows if row["campaign"] == "matrix"]
    platforms = sorted({row["platform"] for row in rows}, reverse=True)
    topologies = sorted({row["topology"] for row in rows})
    groups = sorted({(row["agents"], row["dynamics"]) for row in rows})
    labels = {"original": "origine", "slower": "lent", "faster": "rapide"}
    titles = {"doorway64": "Porte", "counterflow64": "Flux opposés"}
    fig, axes = plt.subplots(len(topologies), len(platforms), figsize=(13, 8),
                             sharey=True, squeeze=False, constrained_layout=True)
    for i, topology in enumerate(topologies):
        for j, platform in enumerate(platforms):
            axis = axes[i, j]
            for x, group in enumerate(groups):
                cohort = sorted((row for row in rows if row["platform"] == platform
                                 and row["topology"] == topology
                                 and (row["agents"], row["dynamics"]) == group), key=lambda row: row["case"])
                if not cohort:
                    raise ValueError("incomplete topology/platform cohort")
                for k, row in enumerate(cohort):
                    offset = (k - (len(cohort) - 1) / 2) * .065
                    axis.scatter(x + offset, row["simulation_s"],
                                 marker="o" if row["passed"] else "x",
                                 color="#168354" if row["passed"] else "#bc3544", s=35)
            axis.set_title(f"{titles.get(topology, topology)} · {platform}")
            axis.set_xticks(range(len(groups)), [f"{n}\n{labels.get(d, d)}" for n, d in groups])
            axis.set_ylim(bottom=0)
            axis.grid(axis="y", alpha=.2)
            if j == 0:
                axis.set_ylabel("Durée simulée jusqu'à l'arrêt (s)")
    fig.suptitle("Ground · Catmull–Rom centripète explicite · seuils d'origine")
    fig.supxlabel("● Vert : tous arrivés ; × rouge : échec conservé, durée jusqu'au refus.\n"
                  "Chaque point représente une pose/un ordre ; aucune comparaison de gain CPU.")
    args.output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(args.output, dpi=150)
    plt.close(fig)


if __name__ == "__main__":
    main()
