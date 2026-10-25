"""Compare native heightfield occupancy captures; never infer missing geometry.

Usage: python render_ground_raster_cells.py reference.json candidate.json output.png
The captures contain row-major cells, dimensions and the actual fixture settings.
"""

import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.colors import ListedColormap
from matplotlib.patches import Patch
import numpy as np


def render(reference, candidate, destination):
    captures = [json.loads(path.read_text(encoding="utf-8")) for path in (reference, candidate)]
    settings = ("width", "depth", "cell_size", "origin", "extent", "triangles")
    assert all(captures[0][key] == captures[1][key] for key in settings)
    fig, axes = plt.subplots(1, 2, figsize=(9, 5.5))
    for axis, data, title in zip(axes, captures, ("Référence", "Correctif")):
        cells = np.asarray(data["cells"]).reshape(data["depth"], data["width"])
        assert data["covered"] == int(cells.sum())
        width, depth = data["width"] * data["cell_size"], data["depth"] * data["cell_size"]
        axis.imshow(cells, origin="lower", extent=(0, width, 0, depth),
                    cmap=ListedColormap(["#f7a6a6", "#218a72"]), vmin=0, vmax=1)
        axis.set_xticks(np.arange(data["width"] + 1) * data["cell_size"])
        axis.set_yticks(np.arange(data["depth"] + 1) * data["cell_size"])
        axis.grid(color="white", linewidth=1)
        axis.set_xlabel("X local (m)")
        axis.set_ylabel("Z local (m)")
        axis.set_title(f"{title} · {data['covered']}/{cells.size} cellules\nstatut natif {data['status']}")
    data = captures[0]
    fig.suptitle("Ground · couverture native du même plan", fontsize=16)
    fig.text(.5, .12,
             f"Release Windows · {data['triangles']} triangles en éventail · demi-étendue {data['extent']:.0e} m\n"
             f"Grille {data['width']} × {data['depth']} · cellule {data['cell_size']} m · origine {data['origin']} m",
             ha="center", fontsize=10)
    fig.legend(handles=[Patch(color="#218a72", label="Span présent"),
                        Patch(color="#f7a6a6", label="Sans span")],
               loc="lower center", ncol=2, frameon=False)
    fig.tight_layout(rect=(0, .27, 1, .90))
    destination.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(destination, dpi=160)
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    render(args.reference, args.candidate, args.output)
