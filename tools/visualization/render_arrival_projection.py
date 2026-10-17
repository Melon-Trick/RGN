"""Compare ordinary-controller endpoint balls in two native Studio reports.

The input-centred ball illustrates a geometric hypothesis, not an implicit
ordinary Ground arrival contract. Legacy reports lack an executed-radius field;
their configured radius is valid here only without a derived formation,
placement or reservation controller.
"""
import argparse
import json
import math
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D
from matplotlib.patches import Circle


def render(before, after, output, agent=0, after_label="Après"):
    reports = [json.loads(path.read_text(encoding="utf-8")) for path in (before, after)]
    configs = [report["scene"]["actors"][agent] for report in reports]
    if configs[0] != configs[1]:
        raise ValueError("The before and after actor configuration must match")
    config = configs[0]
    goal = config["goal"]
    settings = config["controller"]
    radius = settings["arrivalTolerance"] or settings["waypointTolerance"]
    first = reports[0]["agents"][agent]["trail"][-1]
    horizontal = math.hypot(first[0] - goal[0], first[1] - goal[1])
    direction = ((first[0] - goal[0]) / horizontal,
                 (first[1] - goal[1]) / horizontal) if horizontal else (1., 0.)

    def coordinates(point):
        return (sum((point[i] - goal[i]) * direction[i] for i in range(2)),
                point[2] - goal[2])

    metrics = []
    for report in reports:
        observed = report["agents"][agent]
        endpoint, final = observed["route"][-1], observed["trail"][-1]
        if "execution_arrival_tolerance" not in observed:
            scene = report["scene"]
            if (scene.get("formation", {}).get("enabled", False)
                    or report.get("arrival_placement", {}).get("applied", False)
                    or scene.get("reservations", {}).get("enabled", False)
                    or scene.get("reservations_enabled", False)
                    or observed.get("completed_actions", 0)):
                raise ValueError("Legacy report does not expose this derived execution radius")
        execution = observed.get("execution_arrival_tolerance", radius)
        if execution is None or not math.isfinite(execution) or execution <= 0:
            raise ValueError("A positive ordinary controller execution radius is required")
        metrics.append({"endpoint": coordinates(endpoint), "final": coordinates(final),
                        "distance_m": math.dist(final, goal), "execution_radius_m": execution,
                        "requested_radius_m": radius, "arrived": observed["arrival_s"] is not None})
    extent = max(radius, *(math.hypot(*m["endpoint"]) + m["execution_radius_m"]
                          for m in metrics), *(math.hypot(*m["final"]) for m in metrics)) * 1.15
    figure, axes = plt.subplots(1, 2, figsize=(11, 6), facecolor="#f5f7fa")
    for ax, metric, title in zip(axes, metrics, ("Référence", after_label)):
        ax.add_patch(Circle((0, 0), radius, fill=False, color="#793bb3", lw=2))
        ax.add_patch(Circle(metric["endpoint"], metric["execution_radius_m"],
                            color="#128a91", alpha=.15, ec="#128a91", lw=2))
        ax.scatter(*metric["endpoint"], marker="+", s=100, color="#128a91")
        ax.scatter(*metric["final"], marker="x", s=80, color="#222d3a", zorder=4)
        ax.scatter(0, 0, s=20, color="#793bb3")
        ax.set(xlim=(-extent, extent), ylim=(-extent, extent), aspect="equal",
               xlabel="Décalage horizontal depuis le but (m)", ylabel="Décalage vertical (m)",
               title=f"{title} · distance finale 3D {metric['distance_m']:.3f} m\n"
                     f"Rayon exécuté : {metric['execution_radius_m']:.3f} m")
        ax.grid(alpha=.2)
    figure.suptitle(f"Projection Ground · tolérance configurée {radius:.3f} m", fontsize=18)
    figure.legend(handles=[Line2D([], [], color="#793bb3", label="Boule au but saisi"),
                           Line2D([], [], color="#128a91", label="Région exécutée / centre +"),
                           Line2D([], [], marker="x", color="#222d3a", ls="none",
                                      label="Dernière position native")],
                  loc="lower center", ncol=3, frameon=False)
    figure.tight_layout(rect=(0, .09, 1, .94))
    output.parent.mkdir(parents=True, exist_ok=True)
    figure.savefig(output, dpi=150)
    plt.close(figure)
    output.with_suffix(".json").write_text(json.dumps(metrics, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before", type=Path)
    parser.add_argument("after", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--agent", type=int, default=0)
    parser.add_argument("--after-label", default="Après")
    args = parser.parse_args()
    render(args.before, args.after, args.output, args.agent, args.after_label)
