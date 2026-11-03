"""Execute reserved Ground capsules with explicit timing and unchanged requested goals."""
import argparse
import json
from pathlib import Path
import shutil
import struct
import tempfile

from arrival_subregions import fixture as reservation_fixture
from crowd_arrival_region import fixture as crowd_fixture
from crowd_matrix import run
from upright_capsule_audit import upright_capsule_audit


def fixture(height, dynamics, delay_steps=200, *, reserved=True):
    scene = crowd_fixture(False, 8)
    if reserved:
        scene["reservations"] = reservation_fixture("island64", 8)["reservations"]
        scene["editor_schema"] = 4
        scene["reservations"].update(delay_step_seconds=.05, maximum_delay_steps=delay_steps)
    # Agent dimensions cross the public float transport; author that exact value.
    selected_height = struct.unpack("<f", struct.pack("<f", height))[0]
    for actor in scene["actors"]:
        actor["body"] = 0
        actor["profile"]["height"] = selected_height
        if dynamics != "original":
            values = (2., 4., 6., 32.) if dynamics == "slower" else (4.5, 12., 18., 96.)
            actor["profile"].update(zip(("maximumSpeed", "maximumAcceleration",
                                        "maximumDeceleration", "maximumJerk"), values))
    return scene


def execute(executable, output, key, scene, order="forward", transform="identity"):
    # run() retains scene transforms, original regions and native observations.
    # Its default sphere audit remains unchanged; explicitly select the proven
    # capsule contract for this caller, retaining all kinematic/body checks.
    row = run(executable, output, key, order, transform,
              source_scene=scene, original_regions=scene, maximum_steps=3600)
    work = output / key
    source = json.loads((work / "scene.json").read_text(encoding="utf-8"))
    data = json.loads((work / "report.json").read_text(encoding="utf-8"))
    row.update(upright_capsule_audit(data, source))
    reservations = data["reservations"]
    row["configuration_passed"] = (
        reservations["configured_maximum_delay_seconds"]
        == source["reservations"]["maximum_delay_steps"] * source["reservations"]["delay_step_seconds"]
        and reservations["cbs"] == source["reservations"]["cbs"]
        and all(a["profile"]["height"] == b["profile"]["height"]
                and a["profile"]["radius"] == b["profile"]["radius"]
                and a["body"] == b["body"]
                for a, b in zip(data["scene"]["actors"], source["actors"])))
    row["catalog"] = reservations["catalog_result"]
    row["requested_maximum_steps"] = 3600
    row["passed"] = (row["navigation_passed"] and row["safety_passed"]
                     and row["traffic_passed"] and row["original_regions_passed"]
                     and row["configuration_passed"] and row["catalog"]["status"] == 0
                     and row["catalog"]["search_bytes"] <= source["reservations"]["cbs"]["maximum_bytes"])
    (work / "summary.json").write_text(json.dumps(row, indent=2), encoding="utf-8")
    print(key, row["arrived"], row["passed"], flush=True)
    return row


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    live = Path(tempfile.mkdtemp(prefix="rgn-capsule-reservations-"))
    rows = []
    try:
        for height in (.8, 1.2):
            for dynamics in ("original", "slower", "faster"):
                for transform in ("identity", "quarter-turn"):
                    for order in ("forward", "reverse", "shuffle-19"):
                        key = f"height-{height}-{dynamics}-{transform}-{order}"
                        rows.append(execute(args.executable.resolve(), live, key, fixture(height, dynamics),
                                            order, transform))
        rows.append(execute(args.executable.resolve(), live, "long-departure-window",
                            fixture(1.2, "slower", 400)))
    finally:
        (live / "summary.json").write_text(json.dumps(rows, indent=2), encoding="utf-8")
        shutil.copytree(live, args.output / live.name)
    return 0 if len(rows) == 37 and all(row["passed"] for row in rows) else 1


if __name__ == "__main__":
    raise SystemExit(main())
