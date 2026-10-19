"""Compare terminal native observations for inherited and explicit routing."""
import argparse
import json
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt


def render(inherited, selected, output):
    before = {row["case"]: row for row in json.loads(inherited.read_text(encoding="utf-8"))
              if row.get("mode") == "inherited"}
    after = {row["case"]: row for row in json.loads(selected.read_text(encoding="utf-8"))}
    if not before or before.keys() != after.keys():
        raise ValueError("matching nonempty native case sets required")
    cases = sorted(before)
    counts = []
    for case in cases:
        for summary, row in ((inherited, before[case]), (selected, after[case])):
            folder = summary.parent / row["mode"] if "mode" in row else summary.parent
            report = json.loads((folder / case / "report.json").read_text(encoding="utf-8"))
            counts.append(len(report["agents"]))
            if row["navigation"] != "failed" or not row["safety"]["safety_passed"]:
                raise ValueError("figure is scoped to retained safe failures")
    figure, axis = plt.subplots(figsize=(11, max(4, len(cases) * .65)), constrained_layout=True)
    for label, values, offset, colour in (
            ("Routage herite", before, -.18, "#8b97a5"),
            ("Routage explicite", after, .18, "#237b89")):
        bars = axis.barh([i + offset for i in range(len(cases))],
                         [values[case]["terminal"] for case in cases], height=.32,
                         label=label, color=colour)
        axis.bar_label(bars, padding=3, fontsize=9)
    labels = [case.replace("-counterflow64-placement", "").replace("-and-finish", " + fin")
              .replace("forward", "Aller").replace("reverse", "Retour")
              .replace("shuffle-19", "Melange").replace("-guide", " · guidance") for case in cases]
    axis.set(yticks=range(len(cases)), yticklabels=labels, xlim=(0, max(counts) * 1.12),
             xlabel="Etats terminaux observes · acteurs gares au repos")
    axis.invert_yaxis()
    axis.grid(axis="x", alpha=.2)
    axis.set_axisbelow(True)
    axis.legend(loc="lower right")
    axis.set_title("Guidance · choix de routage independant\n"
                   "1 800 pas · plafonds conserves · verdicts failed conserves")
    output.parent.mkdir(parents=True, exist_ok=True)
    figure.savefig(output, dpi=150)
    plt.close(figure)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("inherited", type=Path)
    parser.add_argument("selected", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    render(args.inherited, args.selected, args.output)


if __name__ == "__main__":
    main()
