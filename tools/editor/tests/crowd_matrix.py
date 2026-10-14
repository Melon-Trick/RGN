"""Run diverse Studio crowds; retain failures and independently audit swept bodies."""
import argparse
import copy
import hashlib
import json
import random
from pathlib import Path
import subprocess
import tempfile
import time

from crowd_scenarios import SCENARIOS, configure, generate
from crowd_audit import audit
from crowd_transform import quarter_turn


def run(executable, output, name, order="forward", transform="identity", *, source_scene=None):
    work = output / name
    work.mkdir(parents=True, exist_ok=False)
    scene = generate(name) if source_scene is None else copy.deepcopy(source_scene)
    if transform == "quarter-turn":
        scene = quarter_turn(scene)
    if order == "reverse":
        scene["actors"].reverse()
    elif order == "shuffle-19":
        random.Random(19).shuffle(scene["actors"])
    source = work / "scene.json"
    source.write_text(json.dumps(scene, separators=(",", ":")), encoding="utf-8")
    report = work / "report.json"
    summary = {"case": name, "order": order, "transform": transform,
               "title": scene["name"], "agents": len(scene["actors"]),
               "scene_sha256": hashlib.sha256(source.read_bytes()).hexdigest(),
               "navigation_passed": False, "safety_passed": False}
    start = time.monotonic()
    try:
        with (work / "run.log").open("w", encoding="utf-8") as log:
            process = subprocess.run([str(executable), str(source), str(report), "1800"],
                                     stdout=log, stderr=subprocess.STDOUT, timeout=120, check=False)
        data = json.loads(report.read_text(encoding="utf-8"))
        summary.update(audit(data, scene))
        summary["traffic_enabled"] = data["traffic"]["enabled"]
        summary["traffic_checks"] = sum(a["traffic_routing"]["checks"] for a in data["agents"])
        requested = [a["traffic_routing"] for a in scene["actors"]
                     if a["traffic_routing"]["enabled"]]
        summary["traffic_passed"] = data["traffic"]["enabled"] == scene["traffic"]["enabled"]
        if (scene["traffic"]["enabled"] and requested
                and data["simulation_s"] >= max(a["intervalSeconds"] for a in requested)):
            summary["traffic_passed"] &= (data["traffic"]["collections"] > 0
                                           and summary["traffic_checks"] > 0)
        summary.update(returncode=process.returncode, navigation=data["navigation"], physics=data["physics"],
                       arrived=sum(a["arrival_s"] is not None for a in data["agents"]),
                       steps=data["steps"], simulation_s=data["simulation_s"], build_ms=data["build_ms"],
                       last_step_ms=data["last_step_ms"],
                       failures=[{"name": a["name"], "failure": a["first_failure"]}
                                 for a in data["agents"] if a["first_failure"] is not None])
        summary["navigation_passed"] = (process.returncode in (0, 3)
                                         and data["navigation"] == "succeeded"
                                         and summary["arrived"] == len(scene["actors"])
                                         and not summary["failures"])
    except (subprocess.TimeoutExpired, OSError, ValueError, KeyError) as error:
        summary["error"] = str(error)
    summary["wall_seconds"] = time.monotonic() - start
    summary["passed"] = (summary["navigation_passed"] and summary["safety_passed"]
                         and summary.get("traffic_passed", False))
    (work / "summary.json").write_text(json.dumps(summary, indent=2), encoding="utf-8")
    return summary


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--case", choices=SCENARIOS, action="append")
    parser.add_argument("--order", choices=("forward", "reverse", "shuffle-19"), default="forward")
    parser.add_argument("--transform", choices=("identity", "quarter-turn"), default="identity")
    parser.add_argument("--agents", type=int, action="append", help="Sample the authored population")
    parser.add_argument("--traffic", action="store_true", help="Enable traffic collection and actor routing")
    parser.add_argument("--unique-run", action="store_true", help="Create a fresh child directory for repeatable CTest runs")
    args = parser.parse_args()
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    if args.unique_run:
        output = Path(tempfile.mkdtemp(prefix="run-", dir=output))
    results = []
    for name in args.case or SCENARIOS:
        for count in args.agents or (None,):
            try:
                scene = configure(generate(name), count, args.traffic)
            except ValueError as error:
                parser.error(str(error))
            key = name if count is None else f"{name}-{count}"
            result = run(args.executable.resolve(), output, key, args.order, args.transform,
                         source_scene=scene)
            results.append(result)
            (output / "summary.json").write_text(json.dumps(results, indent=2), encoding="utf-8")
            print(json.dumps({k: v for k, v in result.items() if k != "failures"}), flush=True)
    return 0 if all(r["passed"] for r in results) else 1


if __name__ == "__main__":
    raise SystemExit(main())
