"""Render measured Studio crowd trails, terminal bodies and arrival counts."""
import argparse
import json
from pathlib import Path
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D
from matplotlib.patches import Circle


def render(reference, candidate, output, labels=("Prévision jusqu’à destination", "Arrêt collectif")):
    reports = [json.loads(path.read_text(encoding="utf-8")) for path in (reference, candidate)]
    figure, axes = plt.subplots(1, 3, figsize=(17, 6), gridspec_kw={"width_ratios": [1, 1, .9]}, facecolor="#f4f7fa")
    for axis, report, title in zip(axes[:2], reports, labels):
        axis.add_patch(Circle((0, 0), 10, fill=False, color="#8f9cab", linestyle="--"))
        for actor in report["agents"]:
            points = actor["trail"]
            axis.plot([p[0] for p in points], [p[1] for p in points], color="#057e91", lw=.65, alpha=.65)
            axis.add_patch(Circle(points[-1][:2], .3, color="#c78319", alpha=.85))
        arrived = sum(actor["arrival_s"] is not None for actor in report["agents"])
        axis.set(title=f"{title}\n{arrived}/128 arrivées · {report['simulation_s']:.2f} s simulées",
                 xlim=(-21, 21), ylim=(-21, 21), xlabel="X (m)", ylabel="Y (m)")
        axis.set_aspect("equal")
        axis.grid(alpha=.12)
    for report, label, color in zip(reports, labels, ["#c78319", "#057e91"]):
        times = sorted(actor["arrival_s"] for actor in report["agents"] if actor["arrival_s"] is not None)
        axes[2].step([0] + times + [report["simulation_s"]], [0] + list(range(1, len(times) + 1)) + [len(times)], where="post", label=label, color=color, lw=2)
    axes[2].set(xlabel="Temps simulé (s)", ylabel="Agents arrivés", title="Arrivées mesurées", ylim=(-3, 132))
    axes[2].grid(alpha=.2)
    axes[2].legend(loc="upper left")
    measured = reports[1]
    speed = max(a["maximum_speed_m_s"] for a in measured["agents"])
    jerk = max(a["maximum_jerk_m_s3"] for a in measured["agents"])
    axes[2].text(.04, .08, f"Vitesse max : {speed:.2f} m/s\nJerk max : {jerk:.2f} m/s³\nConstruction : {measured['build_ms']:.1f} ms\nDernier pas : {measured['last_step_ms']:.3f} ms", transform=axes[2].transAxes, fontsize=10)
    figure.suptitle("128 agents · convergence vers une région d’arrivée", fontsize=19, fontweight="bold", x=.05, ha="left")
    figure.legend(handles=[Line2D([0], [0], color="#057e91", label="Trajet : positions observées"),
                           Line2D([0], [0], marker="o", color="#c78319", lw=0, label="Corps : rayon 0,30 m"),
                           Line2D([0], [0], color="#8f9cab", linestyle="--", label="Cercle : région d’arrivée (10 m)")],
                  loc="lower center", ncol=3, frameon=False)
    figure.tight_layout(rect=(0, .07, 1, .9))
    output.parent.mkdir(parents=True, exist_ok=True)
    figure.savefig(output, dpi=150, facecolor=figure.get_facecolor())
    plt.close(figure)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--before-label", default="Prévision jusqu’à destination")
    parser.add_argument("--after-label", default="Arrêt collectif")
    arguments = parser.parse_args()
    render(arguments.reference, arguments.candidate, arguments.output,
           (arguments.before_label, arguments.after_label))
