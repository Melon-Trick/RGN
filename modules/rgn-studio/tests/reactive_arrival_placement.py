"""Replay native reactive placement while preserving all requested goals and radii."""
import argparse
import json
import math
from pathlib import Path
import tempfile

from crowd_matrix import run
from crowd_scenarios import configure, generate


def fixture(topology, count, smoothing, dynamics="original"):
    scene = configure(generate(topology), count)
    scene["arrival_placement"] = dict(enabled=True, algorithm="tangent_grid", option=1,
                                      maximum_options=4, margin=scene["reservations"]["tracking_margin"],
                                      maximum_agents=64, maximum_preparation_bytes=2097152)
    for actor in scene["actors"]:
        if dynamics != "original":
            values = (2., 4., 6., 32.) if dynamics == "slower" else (4.5, 12., 18., 96.)
            actor["profile"].update(zip(("maximumSpeed", "maximumAcceleration",
                                         "maximumDeceleration", "maximumJerk"), values))
        actor["controller"]["motionPlan"]["smoothing"]["mode"] = smoothing
    return scene


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--matrix", action="store_true")
    parser.add_argument("--algorithm", choices=("tangent_grid", "minimum_cost_perimeter"), default="tangent_grid")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    output = Path(tempfile.mkdtemp(prefix="run-", dir=args.output))
    cases = [("doorway64", 16, 2, "identity", "forward", "original"),
             ("doorway64", 16, 3, "identity", "forward", "original"),
             ("counterflow64", 16, 3, "identity", "forward", "original"),
             ("counterflow64", 16, 3, "quarter-turn", "forward", "original")]
    if args.algorithm == "minimum_cost_perimeter":
        cases += [("counterflow64", 16, 3, "identity", "reverse", "original"),
                  ("counterflow64", 16, 3, "quarter-turn", "forward", "slower")]
        cases += [("counterflow64", 8, 3, "quarter-turn", order, "faster")
                  for order in ("forward", "reverse", "shuffle-19")]
    if args.matrix:
        cases += [(topology, count, mode, pose, order, dynamics)
                  for topology in ("doorway64", "counterflow64", "island64")
                  for count in (8, 16) for mode in (3,)
                  for pose in ("identity", "quarter-turn")
                  for order in ("forward", "reverse", "shuffle-19")
                  for dynamics in ("original", "slower", "faster")
                  if (topology, count, mode, pose, order, dynamics) not in cases]
    rows = []
    for topology, count, smoothing, pose, order, dynamics in cases:
        scene = fixture(topology, count, smoothing, dynamics)
        scene["arrival_placement"]["algorithm"] = args.algorithm
        key = f"{topology}-{count}-mode{smoothing}-{pose}-{order}-{dynamics}"
        row = run(args.executable.resolve(), output, key, order, pose,
                  source_scene=scene, original_regions=scene)
        report_path = output / key / "report.json"
        row["execution_subsets_passed"] = False
        if report_path.exists():
            data = json.loads(report_path.read_text(encoding="utf-8"))
            placement = data.get("arrival_placement", {})
            row["native_placement_applied"] = placement.get("applied", False)
            row["preparation_bytes"] = placement.get("preparation_bytes", 0)
            row["execution_subsets_passed"] = row["native_placement_applied"] and all(
                "arrival_subset" in actor and math.dist(actor["trail"][-1], actor["arrival_subset"]["position"])
                    <= actor["arrival_subset"]["tolerance"]
                for actor in data["agents"])
        row["passed"] &= row["execution_subsets_passed"]
        rows.append(row)
        (output / "summary.json").write_text(json.dumps(rows, indent=2), encoding="utf-8")
        print(key, row.get("arrived"), row["passed"], row.get("safety_passed"), flush=True)
    return 0 if all(row["passed"] for row in rows) else 1


if __name__ == "__main__":
    raise SystemExit(main())
