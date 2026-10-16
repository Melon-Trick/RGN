"""Replay actual upright capsules through the public Studio intent consumer."""
import argparse
import json
from pathlib import Path
import shutil
import tempfile

from capsule_reservations import fixture
from crowd_matrix import run
from upright_capsule_audit import upright_capsule_audit


def execute(executable, output, key, scene, order, transform):
    row = run(executable, output, key, order, transform,
              source_scene=scene, original_regions=scene)
    work = output / key
    source = json.loads((work / "scene.json").read_text(encoding="utf-8"))
    data = json.loads((work / "report.json").read_text(encoding="utf-8"))
    row.update(upright_capsule_audit(data, source))
    row["intents"] = data["avoidance_intent_runtime"]
    row["configuration_passed"] = (
        not data["reservations"]["enabled"]
        and data["avoidance_intent_policy"] == source["avoidance_intents"]
        and all(a["profile"] == b["profile"] and a["body"] == b["body"]
                for a, b in zip(data["scene"]["actors"], source["actors"])))
    row["passed"] = (row["navigation_passed"] and row["safety_passed"]
                     and row["traffic_passed"] and row["original_regions_passed"]
                     and row["configuration_passed"])
    (work / "summary.json").write_text(json.dumps(row, indent=2), encoding="utf-8")
    print(key, row["arrived"], row["passed"], flush=True)
    return row


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    live = Path(tempfile.mkdtemp(prefix="rgn-reactive-capsules-"))
    rows = []
    try:
        for height in (.8, 1.2):
            for dynamics in ("original", "slower", "faster"):
                for transform in ("identity", "quarter-turn"):
                    for order in ("forward", "reverse", "shuffle-19"):
                        key = f"height-{height}-{dynamics}-{transform}-{order}"
                        rows.append(execute(args.executable.resolve(), live, key,
                                            fixture(height, dynamics, reserved=False), order, transform))
    finally:
        (live / "summary.json").write_text(json.dumps(rows, indent=2), encoding="utf-8")
        shutil.copytree(live, args.output / live.name)
    return 0 if len(rows) == 36 and all(row["passed"] for row in rows) else 1


if __name__ == "__main__":
    raise SystemExit(main())
