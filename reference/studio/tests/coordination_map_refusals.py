"""Retain an infeasible authored formation as a refusal before CBS execution."""
import argparse
import hashlib
import json
from pathlib import Path
import tempfile

from coordination_maps import map_scenario
from formation_routing import execute


def blocked_targets(scene, targets):
    """Independent horizontal circle/box test for this axis-aligned Ground fixture.

    The native targets provide their clearance, not an oracle answer. Reject
    unsupported fixture geometry instead of silently ignoring rotations.
    """
    boxes = []
    for obstacle in scene["objects"]:
        if not obstacle["enabled"]:
            continue
        transform = obstacle["transform"]
        assert obstacle["kind"] == 0
        assert all(transform[index] == 0 for index in (1, 2, 4, 6, 8, 9))
        boxes.append([(transform[12 + axis] - abs(transform[axis * 5]) / 2,
                       transform[12 + axis] + abs(transform[axis * 5]) / 2)
                      for axis in (0, 1)])
    blocked = []
    for target in targets:
        point, clearance = target["position"], target["clearance"]
        for box in boxes:
            distance_squared = sum(max(low - point[axis], 0, point[axis] - high) ** 2
                                   for axis, (low, high) in enumerate(box))
            if distance_squared < clearance ** 2:
                blocked.append(target["slot"])
                break
    return blocked


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("scene", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    output = Path(tempfile.mkdtemp(prefix="run-", dir=args.output))
    authored = json.loads(args.scene.read_text(encoding="utf-8"))
    rows = []
    for mode, factor in (("exact", 1.), ("bounded_arrival", 1.25)):
        for algorithm in (0, 1):
            scene = map_scenario(authored, algorithm, False)
            scene["reservations"]["cbs"].update(search_algorithm=mode,
                                                 maximum_objective_factor=factor)
            name = f"{mode}-{algorithm}"
            process, data = execute(args.executable.resolve(), output / name, scene)
            formation, catalog = data["formation"], data["reservations"]["catalog_result"]
            blocked = blocked_targets(scene, formation["targets"])
            assert blocked == [2, 3], blocked
            assert all(formation["costs_seconds"][agent * 3 + slot - 1] is None
                       for agent in range(3) for slot in blocked), formation
            assert process.returncode == 1 and data["navigation"] == "failed", data
            assert formation["status"] == 2 and not formation["assignments"], formation
            assert all(catalog[key] == 0 for key in
                       ("expansions", "admitted_nodes", "search_bytes", "fine_queries",
                        "preparation_bytes", "prepared_routes", "conflicts", "arrival_seconds")), catalog
            assert not catalog["selected_routes"], catalog
            assert data["reservations"]["cbs"] == scene["reservations"]["cbs"]
            rows.append({"name": name, "passed": True, "blocked_slots": blocked,
                         "formation_status": formation["status"], "catalog": catalog,
                         "source_sha256": hashlib.sha256(args.scene.read_bytes()).hexdigest()})
            (output / "summary.json").write_text(json.dumps(rows, indent=2), encoding="utf-8")
            print(name, "infeasible targets refused before CBS", flush=True)


if __name__ == "__main__":
    main()
