"""Replay physical-support forecasting under rigid transforms and dynamics changes."""
import argparse
import copy
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from crowd_transform import quarter_turn

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from campaign.quality import evaluate


def replay(executable, scene, directory):
    directory.mkdir(parents=True, exist_ok=True)
    source = directory / "scene.json"
    report = directory / "report.json"
    source.write_text(json.dumps(scene, indent=2) + "\n", encoding="utf-8")
    command = [str(executable), str(source), str(report), "18000", "--debug"]
    with (directory / "run.log").open("w", encoding="utf-8") as log:
        process = subprocess.run(command, stdout=log, stderr=subprocess.STDOUT, timeout=120)
    data = json.loads(report.read_text(encoding="utf-8"))
    failures = []
    if process.returncode not in (0, 3) or data["navigation"] != "succeeded":
        failures.append("native navigation did not complete")
    policy = {"schema": 1, "continuous": {"maximum_slow_episode_s": .5,
              "maximum_slow_s_per_leg": .5, "speed_rounding_m_s": .001}}
    failures.extend(evaluate(data, "support-forecast", policy))
    for actor, config in zip(data["agents"], data["scene"]["actors"]):
        profile = config["profile"]
        if actor["first_failure"] or actor["body_checks"] != data["steps"] + 1:
            failures.append("missing or rejected native body sweep")
        for metric, maximum in (
                ("maximum_acceleration_m_s2", min(profile["maximumAcceleration"],
                                                   profile["maximumDeceleration"]) + .001),
                ("maximum_jerk_m_s3", profile["maximumJerk"] + .001)):
            if actor[metric] > maximum:
                failures.append(f"{metric} exceeded public profile")
    return data, {"command": command, "scene_sha256": hashlib.sha256(source.read_bytes()).hexdigest(),
                  "passed": not failures, "failures": failures, "steps": data["steps"]}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("scene", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    args.output = Path(tempfile.mkdtemp(prefix="run-", dir=args.output))
    original = json.loads(args.scene.read_text(encoding="utf-8"))
    for actor in original["actors"]:
        actor.setdefault("controller", {}).setdefault("motionPlan", {}).setdefault("smoothing", {})["mode"] = 2
    # Capture authored objects through the native scene adapter, then transform the exact
    # resulting triangle world with the same fixture helper as the historical crowd corpus.
    captured, first = replay(args.executable, original, args.output / "authored")
    base = copy.deepcopy(captured["scene"])
    base["objects"] = []
    base["triangles"] = captured["source_geometry"]
    rows = {"authored": first}
    for rotation in range(4):
        for dynamics in ("original", "lower-speed"):
            scene = copy.deepcopy(base)
            if dynamics == "lower-speed":
                for actor in scene["actors"]:
                    actor["profile"]["maximumSpeed"] *= .8
                    actor["speed"] = actor["profile"]["maximumSpeed"]
            for _ in range(rotation):
                scene = quarter_turn(scene)
            name = f"rotation-{rotation}-{dynamics}"
            _, row = replay(args.executable, scene, args.output / name)
            rows[name] = row
    summary = {"passed": all(row["passed"] for row in rows.values()), "cases": rows,
               "scope": "native support/body sweeps and kinematics; host contacts not simulated"}
    (args.output / "summary.json").write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({name: row["passed"] for name, row in rows.items()}))
    return 0 if summary["passed"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
