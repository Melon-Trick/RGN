"""Check compact staging at selected quotas; this is not crowd termination evidence."""
import argparse
import copy
import json
import math
import random
from pathlib import Path
import subprocess
import tempfile

from crowd_audit import audit
from crowd_scenarios import configure, generate
from crowd_transform import quarter_turn


def capture(executable, output, name, scene):
    work = output / name
    work.mkdir()
    source = work / "scene.json"
    report = work / "report.json"
    source.write_text(json.dumps(scene, separators=(",", ":")), encoding="utf-8")
    with (work / "run.log").open("w", encoding="utf-8") as log:
        result = subprocess.run([str(executable), str(source), str(report), "1"],
                                stdout=log, stderr=subprocess.STDOUT, timeout=120, check=False)
    assert result.returncode in (0, 1, 3), "native producer failed before a structured report"
    return json.loads(report.read_text(encoding="utf-8"))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    output = Path(tempfile.mkdtemp(prefix="run-", dir=args.output))
    rows = []
    for count, pose, order in ((8, "identity", "forward"), (16, "quarter-turn", "reverse"),
                               (32, "identity", "shuffle"), (32, "quarter-turn", "forward")):
        scene = configure(generate("counterflow64"), count)
        if pose == "quarter-turn":
            scene = quarter_turn(scene)
        if order == "reverse":
            scene["actors"].reverse()
        elif order == "shuffle":
            random.Random(19).shuffle(scene["actors"])
        # Fixture resource target: 1,100,000 bytes for 32 participants, scaled for smaller
        # populations. Complete ActorState staging exceeded it; compact payloads must fit.
        # This explicit user-selected quota changes neither schema defaults nor route quality.
        scene["arrival_placement"] = {
            "enabled": False, "algorithm": "tangent_grid",
            "maximum_preparation_bytes": 1_100_000 * count // 32}
        key = f"{count}-{pose}-{order}"
        rows.append(check(args.executable.resolve(), output, key, scene))
    (output / "summary.json").write_text(json.dumps({"startup_only": True, "cases": rows},
                                                    indent=2), encoding="utf-8")
    print("Compact cohorts admitted at selected quotas; exact-boundary refusals retained")


def check(executable, output, key, scene):
    original = capture(executable, output, key + "-original", scene)
    selected = copy.deepcopy(scene)
    selected["arrival_placement"]["enabled"] = True
    prepared = capture(executable, output, key + "-prepared", selected)
    placement = prepared["arrival_placement"]
    assert placement["applied"], "compact cohort must fit the selected preparation quota"
    assert placement["prepared_routes"] == placement["participants"] == len(scene["actors"])
    assert placement["preparation_bytes"] <= placement["policy"]["maximum_preparation_bytes"]
    before = original["scene"]["arrival_placement"]
    after = prepared["scene"]["arrival_placement"]
    assert all(after[key] == value for key, value in before.items() if key != "enabled")
    assert original["scene"]["actors"] == prepared["scene"]["actors"]
    assert prepared["steps"] == 1 and audit(prepared, selected)["safety_passed"]
    for initial, actor, request in zip(original["agents"], prepared["agents"], scene["actors"]):
        assert actor["trail"][0] == initial["trail"][0], "startup cannot teleport a participant"
        subset = actor["arrival_subset"]
        assert (math.dist(subset["position"], request["goal"]) + subset["tolerance"]
                <= request["controller"]["arrivalTolerance"])
    limited = copy.deepcopy(selected)
    limited["arrival_placement"]["maximum_preparation_bytes"] = placement["preparation_bytes"] - 1
    refusal = capture(executable, output, key + "-refused", limited)["arrival_placement"]
    assert not refusal["applied"] and refusal["status"] == 4 and refusal["prepared_routes"] > 0
    # The quota one byte below the complete staging peak admits both final path components,
    # then refuses the final single Vec3 target (three binary32 coordinates, 12 fixture bytes).
    # The peak must include those successful partial charges even though publication is refused.
    assert refusal["preparation_bytes"] == placement["preparation_bytes"] - 12, (
        "refused staging must report its actual admitted partial-route peak")
    return {"case": key, "participants": len(scene["actors"]), "preparation": placement,
            "refusal": refusal, "original_inputs_preserved": True, "safety_passed": True}


if __name__ == "__main__":
    main()
