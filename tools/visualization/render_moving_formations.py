"""Render measured native formation executions; no motion is simulated here."""
import argparse
import csv
from contextlib import contextmanager
import gzip
import json
import shutil
import tarfile
import uuid
from pathlib import Path
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.collections import PolyCollection
from matplotlib.lines import Line2D


def text_path(path):
    """Read retained compressed traces or the native test's uncompressed outputs."""
    if path.exists():
        return path.open(encoding="utf-8", newline="")
    return gzip.open(path.with_suffix(path.suffix + ".gz"), "rt", encoding="utf-8", newline="")


@contextmanager
def native_evidence(source, dataset):
    """Read one dataset from a retained tar.xz without extracting unrelated entries."""
    if source.is_dir():
        yield source
        return
    parent = source.resolve().parent
    target = (parent / ("bts-formation-evidence-" + uuid.uuid4().hex)).resolve()
    if not target.is_relative_to(parent):
        raise ValueError("Temporary extraction escaped the evidence directory")
    target.mkdir()
    try:
        found = False
        with tarfile.open(source, "r:xz") as archive:
            for member in archive:
                parts = Path(member.name).parts
                if not parts or parts[0] != dataset:
                    continue
                if len(parts) != 2 or not member.isfile() or parts[1] in (".", "..") or not all(c.isalnum() or c in "-_." for c in parts[1]):
                    raise ValueError("Unsupported trace archive entry")
                with archive.extractfile(member) as data, (target / parts[1]).open("wb") as output:
                    shutil.copyfileobj(data, output)
                found = True
        if not found:
            raise ValueError(f"Dataset missing from archive: {dataset}")
        yield target
    finally:
        shutil.rmtree(target)


def render(source, output, domain, curved=False):
    fig, axes = plt.subplots(3, 2, figsize=(13, 13), height_ratios=(1.5, 1, 1), facecolor="#f4f7fa")
    colors = ("#057e91", "#cb721b")
    maxima = {key: 0. for key in ("speed", "acceleration", "jerk")}
    for column, variant in enumerate(("original", "curved-edited" if curved else "edited")):
        spatial, speed, shape = axes[:, column]
        durations = []
        for reverse in (False, True):
            name = f"{domain}-{variant}-{'return' if reverse else 'out'}"
            with text_path(source / f"{name}-report.json") as stream:
                report = json.load(stream)
            if report["navigation"] != "succeeded" or report["moving_formation"]["status"] != 0:
                raise ValueError(f"Unsuccessful native execution: {name}")
            with text_path(source / f"{name}.csv") as stream:
                rows = list(csv.DictReader(stream))
            values = {key: np.array([float(row[key]) for row in rows]) for key in rows[0]}
            if not all(np.isfinite(value).all() for value in values.values()):
                raise ValueError("Non-finite native trace")
            duration = float(report["simulation_s"])
            durations.append(duration)
            style = "--" if reverse else "-"
            frames = report["moving_formation"]["frames"]
            center = np.mean([frame["origin"] for frame in frames], axis=0)
            if not reverse:
                mesh = np.asarray(report["source_geometry"])
                inside = ((mesh[:, :, 0].max(axis=1) > center[0]-5) &
                          (mesh[:, :, 0].min(axis=1) < center[0]+5) &
                          (mesh[:, :, 1].max(axis=1) > center[1]-4) &
                          (mesh[:, :, 1].min(axis=1) < center[1]+4) &
                          (mesh[:, :, 2].min(axis=1) < center[2]+2) &
                          (mesh[:, :, 2].max(axis=1) > center[2]-2))
                spatial.add_collection(PolyCollection(mesh[inside, :, :2], facecolor="#cbd3da",
                                                       edgecolor="#9daab5", alpha=.2, linewidth=.25))
                guide = np.array([frame["origin"] for frame in frames])
                spatial.plot(guide[:, 0], guide[:, 1], ":", color="#44515d", lw=1)
                for frame in frames:
                    x, y, _ = frame["origin"]
                    half = frame["measured_width"] / 2
                    spatial.plot([x, x], [y-half, y+half], color="#728696", alpha=.35, lw=1)
                spatial.set(xlim=(center[0]-5, center[0]+5), ylim=(center[1]-4, center[1]+4))
            first = values["member"] == 0
            shape.plot(values["time"][first], values["body_width"][first], style,
                       color="#057e91", lw=1.4)
            shape.plot(values["time"][first], values["longitudinal_span"][first], style,
                       color="#8857ad", lw=1.2)
            if not reverse:
                a, b = values["member"] == 0, values["member"] == 1
                for sample in np.linspace(0, np.count_nonzero(a)-1, 7, dtype=int):
                    spatial.plot([values["x"][a][sample], values["x"][b][sample]],
                                 [values["y"][a][sample], values["y"][b][sample]],
                                 color="#8857ad", lw=1, alpha=.8)
            for member, actor in enumerate(report["scene"]["actors"]):
                chosen = values["member"] == member
                t = values["time"][chosen]
                if len(t) < 2 or not np.all(np.diff(t) > 0):
                    raise ValueError("Non-monotonic native group clock")
                x, y = values["x"][chosen], values["y"][chosen]
                spatial.plot(x, y, style, color=colors[member], lw=1.6, alpha=.85)
                spatial.scatter(x[-1], y[-1], color=colors[member], marker="s", s=23)
                speed.plot(t, values["speed"][chosen], style, color=colors[member], lw=1.3)
                speed.axhline(actor["profile"]["maximumSpeed"], color=colors[member], lw=.7, alpha=.45)
                for key in maxima:
                    maxima[key] = max(maxima[key], float(values[key][chosen].max()))
        label = "Courbe libre" if variant == "original" else ("Passage modifie, guide courbe" if curved else "Passage modifie, guide centre")
        widths = [frame["measured_width"] for frame in frames]
        spatial.set_title(f"{label}\nLargeur mesuree : {min(widths):.2f} a {max(widths):.2f} m", fontsize=13)
        spatial.set(xlabel="X (m)", ylabel="Y (m)")
        spatial.set_aspect("equal", adjustable="box")
        speed.set(xlabel="Temps simule (s)", ylabel="Vitesse physique (m/s)", ylim=(0, 2.65), xlim=(0, 50))
        speed.set_title(f"Aller {durations[0]:.2f} s / retour {durations[1]:.2f} s", fontsize=12)
        shape.set(xlabel="Temps simule (s)", ylabel="Etendue du groupe (m)",
                  xlim=(0, 50), ylim=(0, 2.4))
        shape.set_title("Forme executee : largeur des corps / ecart longitudinal", fontsize=11)
        shape.axhline(2.1, color="#52616b", lw=.7, alpha=.5)
        if variant != "original":
            shape.axhline(1.6, color="#b64040", lw=.8, ls=":")
            shape.text(49, 1.63, "ouverture 1.60 m", ha="right", color="#b64040", fontsize=9)
        for axis in (spatial, speed, shape):
            axis.grid(alpha=.16)
    fig.suptitle(f"Formation mobile native - Recast Dungeon - {domain.title()}", fontsize=18, y=.98)
    handles = [Line2D([], [], color=colors[i], lw=2, label=f"Membre {i+1}") for i in range(2)]
    handles += [Line2D([], [], color="#52616b", lw=1.5, label="Aller"),
                Line2D([], [], color="#52616b", lw=1.5, ls="--", label="Retour"),
                Line2D([], [], color="#728696", lw=1, label="Sondes de largeur")]
    fig.legend(handles=handles, loc="lower center", bbox_to_anchor=(.5, .066), ncol=5, frameon=False)
    fig.text(.5, .048, "Forme : bleu = largeur laterale corps inclus ; violet = ecart longitudinal des centres", ha="center", fontsize=10)
    fig.text(.5, .025, f"Maxima observes : vitesse {maxima['speed']:.3f} m/s ; acceleration {maxima['acceleration']:.3f} m/s2 ; jerk {maxima['jerk']:.3f} m/s3", ha="center", fontsize=11)
    fig.tight_layout(rect=(.02, .10, .99, .95), h_pad=3.0)
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=180, facecolor=fig.get_facecolor())
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--domain", choices=("ground", "volume"), required=True)
    parser.add_argument("--curved", action="store_true", help="Show the curved edited guide regression")
    args = parser.parse_args()
    with native_evidence(args.source, "moving_formation_corpus_tests") as source:
        render(source, args.output, args.domain, args.curved)
