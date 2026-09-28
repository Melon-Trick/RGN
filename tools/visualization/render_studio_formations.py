"""Render formation arrivals from the native Studio runner's saved reports."""

import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.collections import PolyCollection
from matplotlib.lines import Line2D
from matplotlib.patches import Patch
from matplotlib.ticker import MaxNLocator
from mpl_toolkits.mplot3d.art3d import Poly3DCollection


def render(ground, flight, output, environment,
           title="Studio · formations exécutées autour d’un obstacle"):
    reports = [json.loads(path.read_text(encoding="utf-8")) for path in (ground, flight)]
    colors = ("#007e94", "#cd7719", "#9b4faa", "#4467c0")
    background, ink = "#f4f7fa", "#203246"
    fig = plt.figure(figsize=(15, 12), facecolor=background)
    grid = fig.add_gridspec(2, 2, height_ratios=(1.65, 1), top=.88, bottom=.17,
                           left=.07, right=.94, hspace=.32, wspace=.24)
    occupied = False
    for column, (report, domain_title) in enumerate(zip(reports, ("Au sol", "En vol"))):
        if report["navigation"] != "succeeded" or report["formation"]["status"] != 0:
            raise ValueError("A successful native formation execution is required")
        spatial = fig.add_subplot(grid[0, column], projection="3d" if column else None)
        speed = fig.add_subplot(grid[1, column])
        geometry = np.asarray(report["source_geometry"])
        if column:
            spatial.add_collection3d(Poly3DCollection(geometry, facecolor="#b4bdc6",
                                                     edgecolor="#8191a0", alpha=.12, lw=.3))
        else:
            spatial.add_collection(PolyCollection(geometry[:, :, :2], facecolor="#d7dfe5",
                                                 edgecolor="#98a6b3", alpha=.8, lw=.3))
        points = []
        for assignment in report["formation"]["assignments"]:
            index = assignment["agent"] - 1
            actor = report["agents"][index]
            if actor["first_failure"] or actor["navigation"] != "succeeded":
                raise ValueError("Formation member did not arrive safely")
            trail = np.asarray(actor["trail"])
            if len(trail) != report["steps"] + 1:
                raise ValueError("Speed plot requires an untruncated fixed-step trail")
            target = np.asarray(assignment["position"])
            color = colors[index % len(colors)]
            dims = 3 if column else 2
            spatial.plot(*trail[:, :dims].T, color=color, lw=2)
            spatial.scatter(*trail[0, :dims], color=color, marker="o", s=35)
            spatial.scatter(*target[:dims], color=color, marker="*", s=130)
            points.extend(trail)
            points.append(target)
            times = np.arange(1, len(trail)) * report["time_step_s"]
            velocities = np.linalg.norm(np.diff(trail, axis=0), axis=1) / report["time_step_s"]
            speed.plot(times, velocities, color=color, lw=1.6, label=f"Agent {index + 1}")
        members = {item["agent"] for item in report["formation"]["assignments"]}
        for index, actor in enumerate(report["agents"], 1):
            if index in members or not actor["trail"]:
                continue
            trail = np.asarray(actor["trail"])
            if not np.all(trail == trail[0]):
                continue
            occupied = True
            point = trail[0]
            spatial.scatter(*point[:3 if column else 2], color="#aa3344", marker="X", s=100)
            points.append(point)
        cloud = np.asarray(points)
        lo, hi = cloud.min(axis=0) - 2, cloud.max(axis=0) + 2
        spatial.set(xlim=(lo[0], hi[0]), ylim=(lo[1], hi[1]), xlabel="X (m)", ylabel="Y (m)")
        if column:
            lo[2], hi[2] = min(0, lo[2]), max(7, hi[2])
            spatial.set(zlim=(lo[2], hi[2]), zlabel="Z (m)")
            spatial.set_box_aspect(hi - lo)
            spatial.view_init(elev=28, azim=-55)
            spatial.zaxis.set_major_locator(MaxNLocator(4))
        else:
            spatial.set_aspect("equal", adjustable="box")
            spatial.grid(alpha=.18)
        spatial.set_title(domain_title, color=ink, fontsize=16, pad=16)
        speed.set(xlabel="Temps simulé (s)", ylabel="Vitesse observée (m/s)", ylim=(0, None))
        speed.grid(alpha=.18)
        speed.legend(frameon=False, ncol=2, fontsize=9)
        fig.text(.07 + column * .465, .105,
                 f"{len(report['formation']['assignments'])} arrivées · "
                 f"Affectation {report['formation']['calculation_ms']:.2f} ms\n"
                 f"Construction {report['build_ms']:.2f} ms · Pas {report['last_step_ms']:.3f} ms",
                 fontsize=11, color=ink)
    fig.suptitle(title, fontsize=22,
                 color=ink, weight="bold", y=.97)
    fig.text(.5, .925, environment, ha="center", fontsize=11, color=ink)
    legend = [
        Line2D([], [], color=ink, label="Ligne : déplacement observé"),
        Line2D([], [], color=ink, marker="o", ls="", label="Rond : départ"),
        Line2D([], [], color=ink, marker="*", ls="", label="Étoile : place attribuée"),
        Patch(facecolor="#b4bdc6", label="Gris : terrain et obstacle")]
    if occupied:
        legend.append(Line2D([], [], color="#aa3344", marker="X", ls="",
                             label="Croix : agent immobile hors formation"))
    fig.legend(handles=legend,
        loc="lower center", bbox_to_anchor=(.5, .02), ncol=2, frameon=False)
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=150, facecolor=background)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("ground", type=Path)
    parser.add_argument("flight", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--environment", required=True)
    parser.add_argument("--title", default="Studio · formations exécutées autour d’un obstacle")
    args = parser.parse_args()
    render(args.ground, args.flight, args.output, args.environment, args.title)
