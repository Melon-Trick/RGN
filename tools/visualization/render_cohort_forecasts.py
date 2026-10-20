"""Show captured native forecasts beside actual shared execution; forecasts are never arrivals."""
import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D
from matplotlib.patches import Circle
import numpy as np


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("prepared", type=Path)
    parser.add_argument("observed", type=Path)
    parser.add_argument("final_capture", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    prepared, observed, final = [json.loads(p.read_text(encoding="utf-8")) for p in
                                 (args.prepared, args.observed, args.final_capture)]
    actors = {a["index"]: a for a in observed["agents"]}
    focused = {row["actor"] for row in final["rows"]}
    old_fixed = {row["index"] for row in prepared["fixed"]}
    start = round(prepared["simulation_s"] / observed["time_step_s"])
    palette = plt.get_cmap("tab10")
    colors = {index: palette((slot * 3) % palette.N)
              for slot, index in enumerate(sorted(focused))}
    fig, axes = plt.subplots(1, 2, figsize=(12, 5))
    all_points = []
    for row in prepared["rows"]:
        index = row["actor"]
        if not row["public_trace_identical"] or row["status"] != 0:
            parser.error("expected complete, public-equivalent native forecasts")
        predicted = np.asarray([state["position"] for state in row["states"]], dtype=float)
        actual = np.asarray(actors[index]["trail"][start:], dtype=float)
        if any(p.ndim != 2 or p.shape[1] != 3 or not len(p) or not np.isfinite(p).all()
               for p in (predicted, actual)):
            parser.error("expected finite native XYZ trajectories")
        color = colors.get(index, "#a4adb3")
        for axis, points in zip(axes, (predicted, actual)):
            axis.plot(points[:, 0], points[:, 1], color=color,
                      lw=1.5 if index in focused else .6, alpha=.9)
            axis.scatter(*points[-1, :2], color=color,
                         marker="D" if axis is axes[0] else "o", s=18)
            all_points.append(points[:, :2])
    for axis in axes:
        for fixed in prepared["fixed"]:
            centre = np.asarray(fixed["position"]) + np.asarray(fixed["offset"])
            axis.add_patch(Circle(centre[:2], fixed["radius"], fill=False,
                                  edgecolor="#a4adb3", linewidth=.5))
            all_points.append(np.asarray([centre[:2]]))
    for fixed in final["fixed"]:
        if fixed["index"] in old_fixed:
            continue
        centre = np.asarray(fixed["position"]) + np.asarray(fixed["offset"])
        axes[1].add_patch(Circle(centre[:2], fixed["radius"], fill=False,
                                 edgecolor="#d68b22", linewidth=1))
        all_points.append(np.asarray([centre[:2]]))
    points = np.concatenate(all_points)
    lower, upper = points.min(axis=0), points.max(axis=0)
    padding = max(float((upper - lower).max()) * .025, .001)
    for axis in axes:
        axis.set(xlabel="X (m)", ylabel="Y (m)",
                 xlim=(lower[0] - padding, upper[0] + padding),
                 ylim=(lower[1] - padding, upper[1] + padding))
        axis.set_aspect("equal")
        axis.grid(alpha=.15)
    axes[0].set_title(f"Prévisions isolées\n{len(prepared['rows'])} fins prévues · autres mobiles exclus")
    axes[1].set_title(f"Exécution partagée\n{len(focused)} suivis non terminaux · verdict {observed['navigation']}")
    fig.suptitle(f"Guidance publiée à {prepared['simulation_s']:.2f} s · observation à "
                 f"{observed['simulation_s']:.2f} s\nUne fin prévue ne constitue pas une arrivée")
    handles = [Line2D([], [], color=colors[index], label=actors[index]["name"])
               for index in sorted(focused)]
    handles += [
        Line2D([], [], color="#a4adb3", label="Autres membres / corps figés initiaux"),
        Line2D([], [], color="#d68b22", marker="o", markerfacecolor="none", linestyle="",
               label="Nouveaux corps garés"),
        Line2D([], [], color="#333333", marker="D", linestyle="", label="Fin prévue"),
        Line2D([], [], color="#333333", marker="o", linestyle="", label="Position observée")]
    fig.legend(handles=handles, loc="lower center", ncol=3, frameon=False)
    fig.tight_layout(rect=(0, .14, 1, .87))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(args.output, dpi=150)
    plt.close(fig)


if __name__ == "__main__":
    main()
