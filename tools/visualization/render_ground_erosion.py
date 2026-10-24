"""Compare area masks exported by the native erosion regression; no navigation is recomputed."""

import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.colors import ListedColormap
from matplotlib.patches import Patch
import numpy as np


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--configuration", required=True)
    args = parser.parse_args()
    captures = [json.loads(path.read_text(encoding="utf-8"))
                for path in (args.reference, args.candidate)]
    width, height = captures[0]["width"], captures[0]["height"]
    radii = [case["radius"] for case in captures[0]["cases"]]
    if width <= 0 or height <= 0 or not radii:
        raise ValueError("Empty native capture")
    for capture in captures:
        if (capture["width"], capture["height"]) != (width, height):
            raise ValueError("Changed grid dimensions")
        if [case["radius"] for case in capture["cases"]] != radii:
            raise ValueError("Changed native radius order")
    fig, axes = plt.subplots(2, len(radii), figsize=(12, 7), squeeze=False,
                             constrained_layout=True)
    for row, capture in enumerate(captures):
        for column, case in enumerate(capture["cases"]):
            mask = np.asarray(case["mask"])
            if mask.size != width * height or not np.isin(mask, [0, 1]).all():
                raise ValueError("Malformed native area mask")
            mask = mask.reshape(height, width)
            axis = axes[row, column]
            axis.imshow(mask, origin="lower", interpolation="nearest", vmin=0, vmax=1,
                        cmap=ListedColormap(["#e5e7eb", "#147d92"]),
                        extent=(-.5, width - .5, -.5, height - .5))
            axis.set_aspect("equal")
            axis.set_title(f"r = {case['radius']} voxels · {int(mask.sum())} spans")
            axis.set_xlabel("x (voxel)")
            if column == 0:
                axis.set_ylabel(("Reference" if row == 0 else "Candidate") + " · z (voxel)")
    fig.suptitle("Ground erosion · native area masks\n" + args.configuration)
    fig.legend(handles=[Patch(color="#147d92", label="Walkable"),
                        Patch(color="#e5e7eb", label="Removed")], loc="lower center", bbox_to_anchor=(.5, -.05), ncol=2)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(args.output, dpi=150, bbox_inches="tight")
    plt.close(fig)


if __name__ == "__main__":
    main()
