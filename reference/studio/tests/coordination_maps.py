"""Exercise coordination on authored Studio terrain, through the native runner."""
import argparse
import copy
import hashlib
import json
import math
from pathlib import Path
import subprocess
import tempfile

from coordination_variants import verify_consumers
from formation_routing import replay, scenario


MAPS = ("warehouse-chicanes", "canyon-ledge", "flight-offset-rings", "flight-shaft")
GENERALIZATION_MAPS = ("city-blocks", "serpentine-walls", "slalom-gates", "flight-asteroids")


def map_scenario(authored, algorithm, reverse, ordinary_volume=False):
    """Compose the existing coordination fixture with an unmodified terrain.

    Three swept spheres start in a longitudinal queue and finish in a column.
    Both anchors come from the authored map; reversing swaps the complete trip.
    Geometry, world resolution, reservations and work budgets remain explicit.
    """
    flight = not authored["ground_mode"]
    result = scenario(3, flight, algorithm, True)
    for key in ("ground_mode", "voxel_size", "triangles", "objects", "bounds", "ground"):
        result[key] = copy.deepcopy(authored[key])
    start, goal = (authored["actors"][0][key] for key in ("start", "goal"))
    if reverse:
        start, goal = goal, start
    direction = [b - a for a, b in zip(start, goal)]
    length = math.sqrt(sum(value * value for value in direction))
    if length == 0:
        raise ValueError("coordination map requires distinct anchors")
    # The fixture's up axis is vertical. Its formation frame must stay orthonormal
    # even when the authored Volume journey rises or falls.
    direction[2] = 0
    norm = math.sqrt(sum(value * value for value in direction))
    if norm == 0:
        raise ValueError("coordination map requires a horizontal formation axis")
    forward = [value / norm for value in direction]
    spacing = 1.5 if flight else .9
    for index, actor in enumerate(result["actors"]):
        actor["start"] = [value - index * spacing * axis for value, axis in zip(start, forward)]
        actor["goal"] = list(goal)
        actor["dynamics"]["forward"] = list(forward)
        if flight and ordinary_volume:
            actor["incremental"]["useFineGraph"] = False
            actor["incrementalFlow"] = False
    result["formation"].update(origin=list(goal), forward=forward)
    result["formation"]["settings"].update(columns=1, spacing=spacing, maximumAssignments=6)
    result["traffic"]["enabled"] = True
    result["reservations"]["route_catalog"]["enabled"] = True
    result["name"] = authored["name"] + (" · retour" if reverse else " · aller")
    if reverse:
        result["actors"].reverse()
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("scenes", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--case", choices=MAPS + GENERALIZATION_MAPS, action="append")
    parser.add_argument("--direction", choices=("both", "outbound", "return"), default="both")
    parser.add_argument("--cbs-search", choices=("exact", "bounded_arrival"),
                        default="exact")
    parser.add_argument("--objective-factor", type=float, default=1.)
    parser.add_argument("--ordinary-volume", action="store_true",
                        help="Explicit ordinary Volume queries; preserve world resolution and quotas")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    output = Path(tempfile.mkdtemp(prefix="run-", dir=args.output))
    rows = []
    for name in args.case or MAPS:
        source = args.scenes / (name + ".json")
        authored = json.loads(source.read_text(encoding="utf-8"))
        ordinary = args.ordinary_volume and not authored["ground_mode"]
        strategies = ((0, "ordinary"),) if ordinary else ((0, "lpa-field"), (1, "dstar-field"))
        for algorithm, label in strategies:
            directions = {"both": (False, True), "outbound": (False,), "return": (True,)}
            for reverse in directions[args.direction]:
                key = f"{name}-{label}-{'return' if reverse else 'outbound'}"
                scene = map_scenario(authored, algorithm, reverse, args.ordinary_volume)
                scene["reservations"]["cbs"].update(search_algorithm=args.cbs_search,
                                                     maximum_objective_factor=args.objective_factor)
                work = output / key
                row = {"name": key, "source_sha256": hashlib.sha256(source.read_bytes()).hexdigest(),
                       "passed": False}
                try:
                    row.update(replay(args.executable.resolve(), work, key, scene))
                    verify_consumers(work / "report.json", scene)
                    data = json.loads((work / "report.json").read_text(encoding="utf-8"))
                    caps = scene["reservations"]["cbs"]
                    assert data["reservations"]["cbs"] == caps, data["reservations"]["cbs"]
                    measured = row["catalog"]
                    assert measured["expansions"] <= caps["maximum_expansions"], measured
                    assert measured["admitted_nodes"] <= caps["maximum_nodes"], measured
                    assert measured["search_bytes"] <= caps["maximum_bytes"], measured
                    row["passed"] = True
                except (AssertionError, subprocess.TimeoutExpired, OSError, ValueError, KeyError) as error:
                    receipt = work / "summary.json"
                    if receipt.exists():
                        row.update(json.loads(receipt.read_text(encoding="utf-8")))
                    row.update(passed=False, error=str(error))
                rows.append(row)
                (output / "summary.json").write_text(json.dumps(rows, indent=2) + "\n", encoding="utf-8")
                print(key, row["passed"], row.get("arrived"), flush=True)
    return 0 if all(row["passed"] for row in rows) else 1


if __name__ == "__main__":
    raise SystemExit(main())
