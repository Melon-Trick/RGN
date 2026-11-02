"""Render measured logical acknowledgements after actual native physical journeys."""

import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


def render(qualification: Path, output: Path, *, labels: list[str] | None = None,
           caption: str | None = None) -> None:
    data = json.loads(qualification.read_text(encoding="utf-8"))
    if labels is None:
        labels = ["Arrivée", "Observation", "Publication", "Agent", "Réservation"]
    if len(labels) != 5:
        raise ValueError("Expected five labels matching the measured category identities")
    if caption is None:
        caption = ("30 parcours et 3245 pas physiques par OS · région réservée pour un seul agent\n"
                   "Aucun mouvement réappliqué, parking promis ou renouvellement de réservation.")
    fig, axes = plt.subplots(1, 2, figsize=(11, 4.4), sharey=True)
    fig.subplots_adjust(top=.77, bottom=.28, wspace=.12)
    for axis, platform in zip(axes, ("windows", "linux")):
        rows = data[platform]["cases"]
        accepted = [sum(int(row[0]) == category and int(row[2]) == 0 for row in rows)
                    for category in range(len(labels))]
        refused = [sum(int(row[0]) == category and int(row[2]) != 0 for row in rows)
                   for category in range(len(labels))]
        if accepted != [6, 0, 0, 0, 0] or refused != [0, 6, 6, 6, 6]:
            raise ValueError("Expected five measured categories over six physical journeys each")
        axis.bar(labels, accepted, color="#167d8d", label="Acquittement accepté")
        axis.bar(labels, refused, bottom=accepted, color="#dd9b3e", label="Acquittement refusé")
        axis.set(title=platform.capitalize(), ylim=(0, 7), xlabel="Contrat exercé")
        axis.tick_params(axis="x", labelsize=9)
        axis.set_axisbelow(True)
        axis.grid(axis="y", alpha=.2)
        for index, count in enumerate(accepted):
            axis.text(index, count + refused[index] + .1, str(count + refused[index]), ha="center")
    axes[0].set_ylabel("Parcours physiques complets")
    fig.suptitle("Arrivée observée puis clôture logique du Service", y=.97, fontsize=16)
    fig.legend(*axes[0].get_legend_handles_labels(), loc="upper center",
               bbox_to_anchor=(.5, .9), ncol=2, frameon=False)
    fig.text(.5, .08, caption, ha="center", fontsize=9)
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=150)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("qualification", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--labels", nargs=5)
    parser.add_argument("--caption")
    arguments = parser.parse_args()
    render(arguments.qualification, arguments.output,
           labels=arguments.labels, caption=arguments.caption)
