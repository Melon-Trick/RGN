"""Replay physical formation assignment with shared and incompatible retained routes."""
import argparse
import json
import math
from pathlib import Path
import subprocess
import tempfile

from crowd_audit import audit
from crowd_scenarios import actor, base


def scenario(count, flight, algorithm, flow, mixed=False, reverse=False):
    scene = base()
    if flight:
        scene["voxel_size"] = 2.
    template = scene["actors"][0]
    sign, z = (-1 if reverse else 1), (4 if flight else 0)
    scene["actors"] = [actor(template, i, (-6 * sign, (i - (count - 1) / 2) * 1.5, z),
                             (6 * sign, 0, z), .25) for i in range(count)]
    for i, value in enumerate(scene["actors"]):
        value["incremental"].update(algorithm=algorithm, useFineGraph=True)
        value["incrementalFlow"] = flow
        if mixed:
            speed = 2. if i % 2 else 3.
            value["profile"]["maximumSpeed"] = value["speed"] = speed
        if flight:
            value["navigation_domain"] = "volume"
            value["profile"]["domains"] = [7321773233912512452]
    scene["formation"].update(enabled=True, origin=[6 * sign, 0, z], forward=[sign, 0, 0])
    scene["formation"]["settings"].update(columns=3, spacing=1.5, maximumAssignments=1)
    scene["reservations"].update(enabled=True, algorithm="cbs", delay_departure=True,
                                  brake_on_conflict=False)
    # Explicit fixture choices keep the request/report contract complete while
    # preserving the original fixed work/node/byte caps. Duration is inactive
    # in fixed mode; the legacy compressed scene remains unchanged.
    scene["reservations"]["cbs"].update(budget_mode="fixed", maximum_seconds=1.)
    return scene


def execute(executable, output, scene):
    """Save an editable input and execute the shared native report entry point."""
    output.mkdir(parents=True, exist_ok=False)
    source, report = output / "scene.json", output / "report.json"
    source.write_text(json.dumps(scene), encoding="utf-8")
    with (output / "run.log").open("w", encoding="utf-8") as log:
        process = subprocess.run([str(executable), str(source), str(report), "1800"],
                                 stdout=log, stderr=subprocess.STDOUT, timeout=120, check=False)
    data = json.loads(report.read_text(encoding="utf-8"))
    return process, data


def replay(executable, output, name, scene):
    process, data = execute(executable, output, scene)
    physical = audit(data, scene)
    formation = data["formation"]
    summary = {"name": name, "returncode": process.returncode, "navigation": data["navigation"],
               "arrived": sum(a["arrival_s"] is not None for a in data["agents"]),
               "cold": formation.get("routing_cold_queries", 0),
               "warm": formation.get("routing_warm_queries", 0),
               "costs": formation["costs_seconds"], "formation_ms": formation["calculation_ms"],
               "retained_memory": data["retained_routing_memory"],
               "catalog": data["reservations"]["catalog_result"],
               **physical}
    (output / "summary.json").write_text(json.dumps(summary, indent=2), encoding="utf-8")
    count = len(scene["actors"])
    assert process.returncode in (0, 3) and data["navigation"] == "succeeded", summary
    assert summary["arrived"] == count and physical["safety_passed"], summary
    assert len(formation["assignments"]) == count, summary
    for assignment in formation["assignments"]:
        endpoint = data["agents"][assignment["agent"] - 1]["trail"][-1]
        assert math.dist(endpoint, assignment["position"]) <= .25, (name, assignment, endpoint)
    return summary


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    output = Path(tempfile.mkdtemp(prefix="run-", dir=args.output))
    results = []
    for flight in (False, True):
        for algorithm, flow in ((0, False), (1, False), (0, True)):
            name = f"{'volume' if flight else 'ground'}-{algorithm}-{flow}"
            scene = scenario(6, flight, algorithm, flow)
            result = replay(args.executable.resolve(), output / name, name, scene)
            assert result["cold"] == 6 and result["warm"] == 30, result
            results.append(result)
            print(name, result["cold"], result["warm"], result["formation_ms"], flush=True)
        name = f"{'volume' if flight else 'ground'}-mixed-return"
        result = replay(args.executable.resolve(), output / name, name,
                        scenario(6, flight, 0, True, mixed=True, reverse=True))
        assert result["cold"] == 36 and result["warm"] == 0, result
        results.append(result)
    # This used to refuse the seventh destination under the unchanged 128 MiB budget.
    # Each agent owns its costs/forecast, while immutable terrain is shared.
    for reverse in (False, True):
        name = f"volume-12-retarget-{reverse}"
        scene = scenario(12, True, 0, True, reverse=reverse)
        scene["formation"]["settings"]["columns"] = 6
        result = replay(args.executable.resolve(), output / name, name, scene)
        memory = result["retained_memory"]
        assert memory["bounded"] and memory["maximum_bytes"] == 128 * 1024 * 1024, memory
        assert 0 < memory["used_bytes"] < memory["maximum_bytes"], memory
        results.append(result)
    for reverse in (False, True):
        name = f"volume-catalog-pair-{reverse}"
        scene = scenario(2, True, 0, True, reverse=reverse)
        scene["reservations"]["route_catalog"]["enabled"] = True
        result = replay(args.executable.resolve(), output / name, name, scene)
        assert result["catalog"]["status"] == 0, result
        assert result["catalog"]["fine_queries"] == 8, result
        assert result["catalog"]["prepared_routes"] > 2, result
        assert result["retained_memory"]["used_bytes"] < 128 * 1024 * 1024, result
        results.append(result)
    (output / "summary.json").write_text(json.dumps(results, indent=2), encoding="utf-8")


if __name__ == "__main__":
    main()
