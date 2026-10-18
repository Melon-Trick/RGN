"""Render measured native ledger observations; no fitting or navigation in Python."""

import argparse
import csv
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


def read(path):
    with path.open(encoding="utf-8", newline="") as source:
        rows = list(csv.DictReader(source))
    result = {}
    for row in rows:
        key = (row["entry"], row["scale"], row["edit"], row["maximum"])
        if key in result:
            raise ValueError("Duplicate native observation")
        fits, success, refused = (bool(int(row[k])) for k in
                                  ("expected_success", "success", "budget_refused"))
        held, released = int(row["held_bytes"]), int(row["final_bytes"])
        result[key] = ((success and not refused and held > 0) if fits else
                       (refused and not success and held == 0)) and released == 0
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    before, after = read(args.reference), read(args.candidate)
    if not before or before.keys() != after.keys():
        raise ValueError("Native observation configurations differ")
    entries = sorted({key[0] for key in before})
    edits = sorted({key[2] for key in before})
    fig, axes = plt.subplots(1, len(entries), figsize=(5.5 * len(entries), 4.5), squeeze=False)
    fig.subplots_adjust(bottom=.24, top=.78, wspace=.3)
    labels = {"0": "Stable", "1": "Libéré", "2": "Remplacé"}
    for axis, entry in zip(axes[0], entries):
        for x, edit in enumerate(edits):
            keys = [k for k in before if k[0] == entry and k[2] == edit]
            for offset, data, label, color in [(-.18, before, "Référence", "#a76b56"),
                                                (.18, after, "Ledger capturé", "#248a76")]:
                value = sum(data[k] for k in keys)
                axis.bar(x + offset, value, width=.34, color=color, label=label if x == 0 else None)
                axis.text(x + offset, value + .12, f"{value}/{len(keys)}", ha="center", fontsize=9)
        maximum = max(sum(k[0] == entry and k[2] == edit for k in before) for edit in edits)
        axis.set(title=entry, xticks=range(len(edits)),
                 xticklabels=[labels.get(edit, edit) for edit in edits],
                 ylim=(0, maximum + 1), ylabel="Contrôles conformes", xlabel="Handle appelant")
        axis.set_yticks(range(maximum + 1))
        axis.grid(axis="y", alpha=.15)
    fig.suptitle(f"Callbacks natifs · ledger choisi conservé · {sum(after.values())}/{len(after)} contrôles", fontsize=15)
    handles, names = axes[0, 0].get_legend_handles_labels()
    fig.legend(handles, names, loc="lower center", bbox_to_anchor=(.5, .07), ncol=2, frameon=False)
    scale_count = len({key[1] for key in before})
    limits = sorted({int(key[3]) for key in before})
    limit_labels = [f"{value / (1024 * 1024):g} Mio" if value >= 1024 * 1024 else
                    f"{value} octet(s)" for value in limits]
    fig.supxlabel(f"{scale_count} échelles · plafonds : {', '.join(limit_labels)} · {len(entries)} API natives\n"
                  "Statuts, charges du ledger original et libérations observés dans le code C++", y=.01, fontsize=9)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(args.output, dpi=160, bbox_inches="tight", pad_inches=.2)
    plt.close(fig)


if __name__ == "__main__":
    main()
