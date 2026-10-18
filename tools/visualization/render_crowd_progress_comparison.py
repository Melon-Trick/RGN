"""Compare native crowd observations at one horizon; never infer joint feasibility."""
import argparse
import json
from pathlib import Path
import sys

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "editor"))
from compare_crowd_progress import compare_reports


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--reference-label", required=True)
    parser.add_argument("--candidate-label", required=True)
    args = parser.parse_args()
    reports = [json.loads(path.read_text(encoding="utf-8"))
               for path in (args.reference, args.candidate)]
    assessment = compare_reports(*reports)
    lost = set(assessment["lost_terminals"]) | set(assessment["lost_arrivals"])
    trails = [np.asarray(actor["trail"], dtype=float)
              for report in reports for actor in report["agents"]]
    if any(path.ndim != 2 or not len(path) or path.shape[1] != 3 or not np.isfinite(path).all()
           for path in trails):
        parser.error("expected nonempty finite native XYZ trails")
    points = np.concatenate(trails)
    lower, upper = points[:, :2].min(axis=0), points[:, :2].max(axis=0)
    padding = max(float((upper - lower).max()) * .025, .001)
    fig, axes = plt.subplots(1, 2, figsize=(12, 5))
    for axis, report, label in zip(axes, reports,
                                   (args.reference_label, args.candidate_label)):
        for actor in report["agents"]:
            path = np.asarray(actor["trail"])
            color = "#b83a44" if actor["index"] in lost else "#89959f"
            axis.plot(path[:, 0], path[:, 1], color=color,
                      lw=1.2 if actor["index"] in lost else .6, alpha=.8)
            axis.scatter(*path[-1, :2], color=color,
                         marker="o" if actor["terminal_observed"] else "x", s=22)
        terminals = sum(actor["terminal_observed"] for actor in report["agents"])
        arrivals = sum(actor["arrival_s"] is not None for actor in report["agents"])
        axis.set(title=f"{label}\n{terminals}/{len(report['agents'])} terminaux observés\n"
                       f"{arrivals} événements d’arrivée\nVerdict natif : {report['navigation']}",
                 xlabel="X (m)", ylabel="Y (m)",
                 xlim=(lower[0] - padding, upper[0] + padding),
                 ylim=(lower[1] - padding, upper[1] + padding))
        axis.title.set_fontsize(11)
        axis.set_aspect("equal")
        axis.grid(alpha=.15)
    ids = ", ".join(map(str, sorted(lost))) or "aucune"
    fig.suptitle(f"Progression collective · {reports[0]['steps']} pas · "
                 f"{reports[0]['simulation_s']:.2f} s simulées\n"
                 f"Réussites individuelles perdues : {ids}")
    fig.legend(handles=[
        Line2D([], [], color="#b83a44", label="Rouge : participant perdant une réussite"),
        Line2D([], [], color="#89959f", label="Gris : autres trajectoires natives"),
        Line2D([], [], color="#333333", marker="o", linestyle="", label="Terminal observé"),
        Line2D([], [], color="#333333", marker="x", linestyle="", label="Non terminal")],
        loc="lower center", ncol=2, frameon=False)
    fig.tight_layout(rect=(0, .1, 1, .88))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(args.output, dpi=150)
    plt.close(fig)


if __name__ == "__main__":
    main()
