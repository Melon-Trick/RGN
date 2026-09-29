"""Plot native large-group and moving-third executions, without simulating motion."""
import argparse
import csv
import json
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.collections import PolyCollection
from matplotlib.lines import Line2D
from matplotlib.patches import Circle
from render_moving_formations import native_evidence, text_path


def load_json(path):
    with text_path(path) as stream:
        return json.load(stream)


def trace(path):
    with text_path(path) as stream:
        rows = list(csv.DictReader(stream))
    values = {key: np.array([float(row[key]) for row in rows]) for key in rows[0]}
    if not all(np.isfinite(value).all() for value in values.values()):
        raise ValueError("Non-finite native trace")
    return values


def geometry(axis, triangles, center, half_x, half_y):
    mesh = np.asarray(triangles)
    inside = ((mesh[:, :, 0].max(axis=1) > center[0]-half_x) &
              (mesh[:, :, 0].min(axis=1) < center[0]+half_x) &
              (mesh[:, :, 1].max(axis=1) > center[1]-half_y) &
              (mesh[:, :, 1].min(axis=1) < center[1]+half_y) &
              (mesh[:, :, 2].min(axis=1) < center[2]+2) &
              (mesh[:, :, 2].max(axis=1) > center[2]-2))
    axis.add_collection(PolyCollection(mesh[inside, :, :2], facecolor="#cbd3da",
                                      edgecolor="#91a1ae", alpha=.22, linewidth=.35))
    axis.set(xlim=(center[0]-half_x, center[0]+half_x),
             ylim=(center[1]-half_y, center[1]+half_y), xlabel="X (m)", ylabel="Y (m)")
    axis.set_aspect("equal", adjustable="box")


def render(source, output, members):
    third = members == 0
    colors = ("#087f93", "#d07720", "#9652ac")
    fig, axes = plt.subplots(2, 2, figsize=(14, 10), height_ratios=(1.35, 1),
                             facecolor="#f4f7fa")
    maxima = dict(speed=0., acceleration=0., jerk=0.)
    for column, domain in enumerate(("ground", "volume")):
        spatial, speed = axes[:, column]
        if third:
            document = load_json(source / f"{domain}-group-scene.json")
            values = trace(source / f"{domain}-third.csv")
            center = document["formation"]["guide"][4]["origin"]
            geometry(spatial, document["triangles"], center, 5, 5)
            for member in range(3):
                selected = values["member"] == member
                spatial.plot(values["x"][selected], values["y"][selected],
                             color=colors[member], lw=1.7)
                t = values["time"][selected]
                sample = np.argmin(abs(t-4))
                spatial.add_patch(Circle((values["x"][selected][sample],
                                          values["y"][selected][sample]), .15,
                                         facecolor=colors[member], edgecolor="#263746"))
                speed.plot(t, values["speed"][selected], color=colors[member], lw=1.5)
            speed.axvspan(0, 4, color="#dce5ed", alpha=.7)
            speed.axvline(4, color="#637383", ls=":", lw=1)
            speed.text(2, 2.15, "Attente reservee\ndu groupe", ha="center", fontsize=11)
            spatial.set_title(f"{domain.title()} : croisement reserve\nDisques : corps a t = 4 s", fontsize=13)
            speed.set(xlim=(0, 14), ylim=(0, 2.6))
            datasets = [values]
        else:
            datasets = []
            separations, widths = [], []
            for reverse in (False, True):
                name = f"{members}-{domain}-edited-{'return' if reverse else 'out'}"
                report = load_json(source / f"{name}-report.json")
                if report["navigation"] != "succeeded":
                    raise ValueError(f"Unsuccessful native run: {name}")
                values = trace(source / f"{name}.csv")
                datasets.append(values)
                center = report["moving_formation"]["frames"][2]["origin"]
                if not reverse:
                    geometry(spatial, report["source_geometry"], center, 10, 4.3)
                style = "--" if reverse else "-"
                for member in range(members):
                    selected = values["member"] == member
                    t = values["time"][selected]
                    spatial.plot(values["x"][selected], values["y"][selected], style,
                                 color=colors[1 if member == 0 else 0], alpha=.3, lw=1)
                    if not reverse:
                        sample = np.argmin(abs(t-6))
                        spatial.add_patch(Circle((values["x"][selected][sample],
                                                  values["y"][selected][sample]), .15,
                                                 facecolor=colors[1 if member == 0 else 0],
                                                 edgecolor="#263746", linewidth=.7))
                times = values["time"][values["member"] == 0]
                v = np.stack([values["speed"][values["member"] == i] for i in range(members)])
                speed.plot(times, v[0], style, color=colors[1], lw=1.7)
                speed.plot(times, v[1:].max(axis=0), style, color=colors[0], lw=1.1)
                separations.append(float(values["separation"].min()))
                widths.append(float(values["body_width"].max()))
            spatial.set_title(f"{domain.title()} : {members} corps a t = 6 s\n"
                              f"Largeur {max(widths):.2f} m / ouverture 2.20 m", fontsize=13)
            speed.set_title(f"Arrivee 10.33 s / distance entre centres >= {min(separations):.2f} m", fontsize=12)
            speed.set(xlim=(0, 12), ylim=(0, 2.6))
        speed.axhline(1.5, color="#657383", lw=.7, alpha=.5)
        speed.axhline(2.5, color="#657383", lw=.7, alpha=.5)
        speed.set(xlabel="Temps simule (s)", ylabel="Vitesse appliquee (m/s)")
        for values in datasets:
            for key in maxima:
                maxima[key] = max(maxima[key], float(values[key].max()))
        spatial.grid(alpha=.12)
        speed.grid(alpha=.16)
    title = "Groupe et tiers mobile : attente reservee puis croisement" if third else f"Formation de {members} membres : passage physique Recast Dungeon"
    fig.suptitle(title, fontsize=17, y=.98)
    labels = ("Groupe 1", "Groupe 2", "Tiers mobile") if third else ("Membres limites a 1.5 m/s", "Membre limite a 2.5 m/s")
    handles = [Line2D([], [], color=colors[i], lw=2, label=label) for i, label in enumerate(labels)]
    if not third:
        handles += [Line2D([], [], color="#536371", label="Aller"),
                    Line2D([], [], color="#536371", ls="--", label="Retour")]
    fig.legend(handles=handles, loc="lower center", bbox_to_anchor=(.5, .065), ncol=len(handles), frameon=False)
    fig.text(.5, .04, f"Maxima traces : v {maxima['speed']:.3f} m/s ; a {maxima['acceleration']:.3f} m/s2 ; jerk {maxima['jerk']:.3f} m/s3", ha="center", fontsize=11)
    fig.text(.5, .018, "Source : positions et etats natifs effectivement appliques ; aucune simulation Python", ha="center", fontsize=10)
    fig.tight_layout(rect=(.02, .12, .99, .94), h_pad=3)
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=180, facecolor=fig.get_facecolor())
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--members", type=int, choices=(0, 8, 16), required=True,
                        help="0 selects the moving-third replay")
    args = parser.parse_args()
    dataset = "moving_formation_third_tests" if args.members == 0 else "moving_formation_groups_tests"
    with native_evidence(args.source, dataset) as source:
        render(source, args.output, args.members)
