"""Render observed native execution captures; never synthesize a movement."""
import argparse
import csv
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.collections import LineCollection
from matplotlib.lines import Line2D
from matplotlib.patches import Rectangle
import numpy as np


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path)
    parser.add_argument("--case", required=True)
    parser.add_argument("--maximum-bytes", type=int, required=True)
    parser.add_argument("--context", required=True)
    args = parser.parse_args()
    if args.maximum_bytes <= 0 or args.source.stat().st_size > args.maximum_bytes:
        parser.error("Capture exceeds explicit byte limit")
    # Producer owns this development format in tests/support/execution_capture.h.
    with args.source.open(encoding="utf-8", newline="") as source:
        rows = [row for row in csv.DictReader(source) if row["case"] == args.case]
    origins = [r for r in rows if r["kind"] == "origin"]
    states = [r for r in rows if r["kind"] == "state"]
    if len(origins) != 1 or not states:
        parser.error("Case needs one native origin and physical observations")
    def vector(row, keys):
        value = np.array([float(row[key]) for key in keys])
        if not np.isfinite(value).all():
            parser.error("Non-finite native capture")
        return value
    origin = vector(origins[0], ("x", "y", "z"))
    actual = np.array([vector(r, ("x", "y", "z")) for r in states]) - origin
    predicted = np.array([vector(r, ("px", "py", "pz")) for r in states]) - origin
    velocity = np.array([vector(r, ("x2", "y2", "z2")) for r in states])
    predicted_velocity = np.array([vector(r, ("pvx", "pvy", "pvz")) for r in states])
    time = np.array([float(r["time"]) for r in states])
    if not np.isfinite(time).all() or (np.diff(time) < 0).any():
        parser.error("Invalid physical observation times")
    models = sorted({r["model"] for r in states})
    colors = dict(zip(models, plt.get_cmap("tab10").colors))
    plt.rcParams.update({"font.family": "DejaVu Sans", "font.size": 10})
    figure, axes = plt.subplots(3, 1, figsize=(13, 9), facecolor="#f5f7fa",
        gridspec_kw={"height_ratios": [1.1, 1.5, 1]})
    for axis, indices, title in [(axes[0], (0, 2), "Top view · physical center"),
                                 (axes[1], (0, 1), "Side view · physical center")]:
        for row in rows:
            if row["kind"] not in ("floor", "obstacle"):
                continue
            a = vector(row, ("x", "y", "z")) - origin
            b = vector(row, ("x2", "y2", "z2")) - origin
            x, y = indices
            if a[y] == b[y]:
                axis.plot([a[x], b[x]], [a[y], b[y]], color="#64748b", lw=3)
            else:
                axis.add_patch(Rectangle((a[x], a[y]), b[x]-a[x], b[y]-a[y],
                    facecolor="#cbd5e1", edgecolor="#64748b"))
        segments = np.stack([actual[:-1, indices], actual[1:, indices]], axis=1)
        axis.add_collection(LineCollection(segments,
            colors=[colors[r["model"]] for r in states[1:]], linewidths=3))
        axis.plot(predicted[:, indices[0]], predicted[:, indices[1]], "--",
            color="#111827", lw=1, alpha=.8)
        axis.scatter(actual[[0, -1], indices[0]], actual[[0, -1], indices[1]],
            c=["#15803d", "#b91c1c"], zorder=5, s=30)
        axis.autoscale_view()
        axis.margins(.03, .15)
        axis.set_aspect("equal", adjustable="box")
        axis.set(xlabel="Local X", ylabel="Local " + ("Z" if indices[1] == 2 else "Y"), title=title)
    position_error = np.linalg.norm(actual-predicted, axis=1)
    velocity_error = np.linalg.norm(velocity-predicted_velocity, axis=1)
    axes[2].plot(time, position_error, label="Position error (world units)", color="#2563eb")
    axes[2].plot(time, velocity_error, label="Velocity error (units / s)", color="#d97706")
    axes[2].set(xlabel="Physical time (s)", ylabel="Observed − predicted", title="Independent force integration · numerical error")
    axes[2].ticklabel_format(axis="y", style="sci", scilimits=(0, 0))
    axes[2].legend(loc="upper left", frameon=False)
    figure.suptitle("RGN · applied walk / jump / dash", fontsize=17, fontweight="bold", y=.98)
    figure.text(.5, .94, args.context + " · " + args.case, ha="center", fontsize=9)
    handles = [Line2D([], [], color=color, lw=3, label=model) for model, color in colors.items()]
    handles += [Line2D([], [], color="#111827", ls="--", label="Prediction (diagnostic only)")]
    figure.legend(handles=handles, loc="lower center", bbox_to_anchor=(.5, .035), ncol=4, frameon=False)
    figure.text(.5, .015, f"{len(states)} observations · max position error {position_error.max():.3g} · "
        f"max velocity error {velocity_error.max():.3g} · ideal test host, not Minecraft", ha="center", fontsize=9)
    figure.subplots_adjust(top=.89, bottom=.13, left=.09, right=.97, hspace=.8)
    figure.savefig(args.destination, dpi=140, facecolor=figure.get_facecolor())
    plt.close(figure)


if __name__ == "__main__":
    main()
