"""Render the retained native/Studio observations; no simulation or image editing."""
import csv
import lzma
import os
from pathlib import Path
import tempfile

with tempfile.TemporaryDirectory(prefix="rgn-tracking-plot-") as cache:
    os.environ["MPLCONFIGDIR"] = cache
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    folder = Path(__file__).resolve().parent
    with lzma.open(folder / "profile.csv.xz", "rt", encoding="utf-8", newline="") as stream:
        rows = list(csv.DictReader(stream))
    variants = [
        ("reference", "Référence", "#6d6e71"),
        ("gap_only", "Distance de freinage seule", "#d18a1e"),
        ("gap_and_capture", "Distance + capture exacte", "#007f83"),
    ]
    figure, axes = plt.subplots(2, 2, figsize=(12, 8))
    for variant, label, color in variants:
        data = [row for row in rows if row["variant"] == variant]
        time = [float(row["seconds"]) for row in data]
        axes[0, 0].plot([float(row["x"]) for row in data],
                        [float(row["y"]) for row in data], color=color, label=label)
        axes[0, 1].plot(time, [float(row["distance"]) for row in data], color=color)
        axes[1, 0].plot(time, [float(row["speed"]) for row in data], color=color)
        axes[1, 1].plot(time, [float(row["acceleration"]) for row in data], color=color)
    axes[0, 0].set(title="Observations, projection XY", xlabel="X (m)", ylabel="Y (m)")
    axes[0, 0].set_aspect("equal", adjustable="box")
    axes[0, 1].set(title="Progression mesurée", xlabel="Temps (s)", ylabel="Distance parcourue (m)",
                    xlim=(0, 30), ylim=(0, 86))
    axes[1, 0].set(title="Vitesse observée", xlabel="Temps (s)", ylabel="Norme (m/s)",
                    xlim=(0, 30), ylim=(0, 3.2))
    axes[1, 1].set(title="Fin : relâchement de l'accélération", xlabel="Temps (s)",
                    ylabel="Norme (m/s²)", xlim=(29.5, 30), ylim=(0, 8.2))
    for axis in axes.flat:
        axis.grid(alpha=.2)
    handles, labels = axes[0, 0].get_legend_handles_labels()
    figure.legend(handles, labels, loc="upper center", bbox_to_anchor=(.5, .94), ncol=3)
    figure.suptitle("Recast 1 aller — plafond conservé : 1 800 pas", fontsize=15)
    figure.text(.5, .025, "Référence : incomplète à 1 800 pas ; correctif : repos observé à 1 799 pas.\n"
                "Vue d'un seul trajet, sans obstacles dessinés ; matrice complète : 20 → 24 arrivées sur 32.",
                ha="center", fontsize=10)
    figure.tight_layout(rect=(0, .075, 1, .9))
    figure.savefig(folder / "profile.png", dpi=150)
    plt.close(figure)
