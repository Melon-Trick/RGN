"""Plot controller derivatives captured by the native reservation execution regression."""

import argparse
import csv
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


def render_group(rows, output, environment, title="CBS · réservations exécutées", *,
                 terminal_label="Arrivée", group_labels=None, agent_legend=True, show_height=False):
    """Render measured multi-agent playback, keeping each route direction separate."""
    directions = sorted({row["direction"] for row in rows})
    colors = ("#00879a", "#ce811e", "#7950a5", "#4265ad")
    background, ink = "#f4f7fa", "#203246"
    # One direction still needs room for several agents and the shared legend.
    fig, axes = plt.subplots(3 if show_height else 2, len(directions), squeeze=False,
                             figsize=(max(12, 7 * len(directions)), 13 if show_height else 10), facecolor=background)
    fig.subplots_adjust(top=.81, bottom=.14, hspace=.32, wspace=.25)
    all_points = np.array([[float(row[key]) for key in ("x", "y")] for row in rows])
    lower, upper = all_points.min(axis=0), all_points.max(axis=0)
    margin = np.maximum((upper - lower) * .12, .5)
    duration = max(float(row["seconds"]) for row in rows)
    maximum_speed = max(float(row["maximum_speed"]) for row in rows)
    height_limits = np.array([float(row["z"]) for row in rows])
    for column, direction in enumerate(directions):
        selected = [row for row in rows if row["direction"] == direction]
        agents = sorted({row["agent"] for row in selected}, key=int)
        spatial, speed_plot = axes[:2, column]
        for index, agent in enumerate(agents):
            samples = [row for row in selected if row["agent"] == agent]
            times = np.array([float(row["seconds"]) for row in samples])
            points = np.array([[float(row[key]) for key in ("x", "y", "z")]
                               for row in samples])
            speeds = np.array([float(row["speed"]) for row in samples])
            limits = np.array([float(row["maximum_speed"]) for row in samples])
            if (len(times) < 2 or not np.all(np.diff(times) > 0)
                    or not all(np.isfinite(value).all() for value in (times, points, speeds, limits))):
                raise ValueError("Invalid native group playback samples")
            if not show_height and np.ptp(points[:, 2]) > 1.e-5:
                raise ValueError("This top-down evidence view requires a planar playback")
            color = colors[index % len(colors)]
            spatial.plot(points[:, 0], points[:, 1], color=color, lw=2,
                         label=f"Agent {agent} · trajet exécuté" if agent_legend else None)
            spatial.scatter(*points[0, :2], color=color, marker="o", s=40)
            spatial.scatter(*points[-1, :2], color=color, marker="*", s=130)
            if show_height:
                axes[2, column].plot(times, points[:, 2], color=color, lw=2)
            speed_plot.plot(times, speeds, color=color, lw=2)
            speed_plot.plot(times, limits, color=color, ls="--", lw=1, alpha=.65)
        labels = group_labels if group_labels is not None else {"forward": "Aller", "reverse": "Retour"}
        spatial.set_title(labels.get(direction, direction), fontsize=17)
        spatial.set(xlabel="X (m)", ylabel="Y (m)",
                    xlim=(lower[0] - margin[0], upper[0] + margin[0]),
                    ylim=(lower[1] - margin[1], upper[1] + margin[1]))
        spatial.set_aspect("equal", adjustable="box")
        speed_plot.set(xlabel="Temps simulé (s)", ylabel="Vitesse observée (m/s)",
                       xlim=(0, duration * 1.02), ylim=(0, maximum_speed * 1.08))
        if show_height:
            padding = max(float(np.ptp(height_limits)) * .1, .001)
            axes[2, column].set(xlabel="Temps simulé (s)", ylabel="Z observé (m)",
                                xlim=(0, duration * 1.02),
                                ylim=(height_limits.min()-padding, height_limits.max()+padding))
            axes[2, column].grid(alpha=.2)
        for axis in (spatial, speed_plot):
            axis.grid(alpha=.2)
    fig.text(.08, .94, title, color=ink, fontsize=25, weight="bold")
    fig.text(.08, .89, environment, color=ink, fontsize=12)
    if agent_legend:
        fig.legend(*axes[0, 0].get_legend_handles_labels(), loc="upper left",
                   bbox_to_anchor=(.075, .875), frameon=False, ncol=4, fontsize=11)
    fig.text(.08, .06, f"● Premier échantillon   ★ {terminal_label}   — Vitesse observée   – – Limite de l’agent",
             color=ink, fontsize=12)
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=150, facecolor=background)
    plt.close(fig)


def render_playback(rows, output, environment):
    """Compare captured native positions, including externally predicted action ticks."""
    data = {key: np.array([float(row[key]) for row in rows]) for key in rows[0]}
    times = data["seconds"]
    expected = np.column_stack([data[axis] for axis in ("x", "y", "z")])
    actual = np.column_stack([data[f"observed_{axis}"] for axis in ("x", "y", "z")])
    if len(times) < 2 or not np.all(np.diff(times) > 0) or not np.array_equal(expected, actual):
        raise ValueError("Invalid clock or execution differs from the native forecast")
    background, ink, teal, orange = "#f4f7fa", "#203246", "#00879a", "#ce811e"
    fig, axes = plt.subplots(2, 1, figsize=(12, 8), sharex=True, facecolor=background)
    fig.subplots_adjust(top=.78, bottom=.12, left=.10, right=.96, hspace=.28)
    axes[0].plot(times, expected[:, 0], color=orange, lw=4, label="Prévu · position calculée")
    axes[0].plot(times, actual[:, 0], color=teal, ls="--", lw=2, label="Exécuté · position observée")
    axes[0].set(ylabel="X (m)")
    speed = np.linalg.norm(np.diff(actual, axis=0), axis=1) / np.diff(times)
    axes[1].plot(times[1:], speed, color=teal, lw=2)
    axes[1].set(ylabel="Vitesse observée (m/s)", xlabel="Temps simulé (s)", ylim=(0, None))
    for axis in axes:
        axis.grid(alpha=.2)
        axis.set_xlim(times[0], times[-1])
    fig.text(.10, .94, "Prévision / exécution réservée", color=ink, fontsize=24, weight="bold")
    fig.text(.10, .89, f"{len(times)-1} pas · {times[-1]-times[0]:.3f} s · écart 3D : 0 m · {environment}",
             color=ink, fontsize=12)
    fig.legend(*axes[0].get_legend_handles_labels(), loc="upper left", bbox_to_anchor=(.09, .855),
               frameon=False, ncol=2)
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=150, facecolor=background)
    plt.close(fig)


def render(source, output, environment, group_title="CBS · réservations exécutées"):
    with source.open(newline="", encoding="utf-8") as stream:
        rows = list(csv.DictReader(stream))
    if not rows:
        raise ValueError("Missing native execution samples")
    if "agent" in rows[0] and "direction" in rows[0]:
        render_group(rows, output, environment, group_title)
        return
    if "observed_x" in rows[0]:
        render_playback(rows, output, environment)
        return
    data = {key: np.array([float(row[key]) for row in rows]) for key in rows[0]}
    if not np.array_equal(data["speed"], data["reference_speed"]):
        raise ValueError("Reservation gate changed the reference controller speed")
    times = data["seconds"]
    acceleration = np.sqrt(sum(data[axis] ** 2 for axis in ("ax", "ay", "az")))
    jerk = np.sqrt(sum(data[axis] ** 2 for axis in ("jx", "jy", "jz")))
    background, ink, teal, orange = "#f4f7fa", "#203246", "#00879a", "#ce811e"
    fig, axes = plt.subplots(3, 1, figsize=(12, 9), sharex=True, facecolor=background)
    fig.subplots_adjust(top=.80, bottom=.12, left=.10, right=.96, hspace=.23)
    reference, = axes[0].plot(times, data["reference_speed"], color=orange, lw=3)
    measured, = axes[0].plot(times, data["speed"], color=teal, ls="--", lw=2)
    axes[0].set(ylabel="Vitesse (m/s)")
    axes[1].plot(times, acceleration, color=teal, lw=2)
    axes[1].set(ylabel="Accélération (m/s²)")
    axes[2].plot(times, jerk, color=teal, lw=2)
    axes[2].set(ylabel="Jerk (m/s³)", xlabel="Temps simulé (s)")
    for axis in axes:
        axis.set_xlim(0, times[-1])
        axis.set_ylim(bottom=0)
        axis.grid(alpha=.2)
    fig.text(.10, .945, "Vol · exécution sous réservation", color=ink, fontsize=24, weight="bold")
    fig.text(.10, .90, f"{len(rows)} pas validés · {times[-1]:.3f} s simulées · "
             f"vitesse maximale {data['speed'].max():.2f} m/s", color=ink, fontsize=12)
    fig.legend((reference, measured), ("Référence · contrôleur sans réservation",
                                     "Réservé · même commande après contrôle"),
               loc="upper left", bbox_to_anchor=(.09, .87), frameon=False, ncol=2)
    updates = data["update_us"]
    fig.text(.10, .042, f"Update médian {np.median(updates):.1f} µs · p95 "
             f"{np.percentile(updates, 95):.1f} µs · {environment}",
             color=ink, fontsize=11)
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=150, facecolor=background)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--environment", required=True, help="Actual platform and build configuration")
    parser.add_argument("--group-title", default="CBS · réservations exécutées",
                        help="Actual producer or execution contract for multi-agent captures")
    args = parser.parse_args()
    render(args.input, args.output, args.environment, args.group_title)
