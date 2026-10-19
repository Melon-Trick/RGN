"""Compare admitted staging and sampled process heap from native route-observation runs."""
import argparse
import json
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt


def render(compatibility, massif, output):
    retained = [row for row in json.loads(compatibility.read_text(encoding="utf-8"))
                if row["case"].endswith("-32")]
    sampled = json.loads(massif.read_text(encoding="utf-8"))
    fig, axes = plt.subplots(1, 2, figsize=(11, 5))
    panels = [(retained, "Preparation admise - 32 agents", "before_peak", "after_peak"),
              (sampled, "Pic de heap echantillonne - Massif", None, None)]
    for ax, (rows, title, before_key, after_key) in zip(axes, panels):
        before = [row[before_key] if before_key else row["roles"]["reference"]["peak_heap_bytes"]
                  for row in rows]
        after = [row[after_key] if after_key else row["roles"]["candidate"]["peak_heap_bytes"]
                 for row in rows]
        positions = list(range(len(rows)))
        ax.bar([i - .18 for i in positions], [v / 2**20 for v in before], .36,
               color="#748596", label="Reference")
        ax.bar([i + .18 for i in positions], [v / 2**20 for v in after], .36,
               color="#218b86", label="Copie liberee")
        for i, old, new in zip(positions, before, after):
            ax.text(i, old / 2**20, f"-{100 * (old-new) / old:.1f}%", ha="center", va="bottom")
        ax.set_xticks(positions, [row["case"].replace("64-32", "") for row in rows])
        ax.set_title(title)
        ax.set_ylabel("Mio")
        ax.set_ylim(0, max(before) / 2**20 * 1.18)
    fig.suptitle("Memes entrees, routes et premier pas ; plafonds inchanges")
    handles, labels = axes[0].get_legend_handles_labels()
    fig.legend(handles, labels, loc="lower center", bbox_to_anchor=(.5, .07), ncol=2, frameon=False)
    fig.text(.5, .025, "Deux mesures distinctes : ledger de preparation / heap instrumente ; aucune borne RSS",
             ha="center")
    fig.tight_layout(rect=(0, .19, 1, .94))
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=160)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compatibility", type=Path, required=True)
    parser.add_argument("--massif", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    render(args.compatibility, args.massif, args.output)
