"""Keep final-region arrival under Ground crowd interactions and explicit smoothing."""
import argparse
import itertools
import json
from pathlib import Path
import tempfile

from crowd_matrix import run
from crowd_scenarios import configure, generate, separate_targets


def fixture(slower, count=4, *, topology="island64", exact_targets=False):
    scene = configure(generate(topology), count)
    if topology == "island64":
        scene["name"] = f"Trou · {count} participants · région finale"
    if slower:
        for actor in scene["actors"]:
            actor["profile"].update(maximumSpeed=2., maximumAcceleration=4.,
                                     maximumDeceleration=6., maximumJerk=32.)
    return separate_targets(scene) if exact_targets else scene


def qualify_smoothing(result, data, mode, count):
    """Require complete curves in this positive campaign; preserve missing-report failures."""
    result.update(smoothing_mode=mode, curved_plans=0, configuration_passed=False)
    if data is not None:
        result["curved_plans"] = sum(a["curve_length_m"] > 0 for a in data["agents"])
        result["configuration_passed"] = all(
            a["controller"]["motionPlan"]["smoothing"]["mode"] == mode
            for a in data["scene"]["actors"])
    result["passed"] &= (result["configuration_passed"] and result["curved_plans"] == count)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--case", choices=("island64", "doorway64", "counterflow64"), action="append")
    parser.add_argument("--agents", type=int, action="append")
    parser.add_argument("--dynamics", choices=("original", "slower", "faster"), action="append")
    parser.add_argument("--exact-targets", action="store_true",
                        help="Replay authored distinct point goals inside the original regions")
    parser.add_argument("--smoothing-mode", type=int, choices=(1, 2, 3, 9),
                        help="Require complete curves from one of the qualified fitting families")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    output = Path(tempfile.mkdtemp(prefix="run-", dir=args.output))
    results = []
    for topology, count, dynamics, transform, order in itertools.product(
            args.case or ("island64",), args.agents or (4,), args.dynamics or ("original", "slower"),
            ("identity", "quarter-turn"), ("forward", "reverse", "shuffle-19")):
        original = fixture(dynamics == "slower", count, topology=topology)
        if dynamics == "faster":
            for actor in original["actors"]:
                actor["profile"].update(maximumSpeed=4.5, maximumAcceleration=12.,
                                         maximumDeceleration=18., maximumJerk=96.)
        if args.smoothing_mode is not None:
            for actor in original["actors"]:
                actor["controller"]["motionPlan"]["smoothing"]["mode"] = args.smoothing_mode
        scene = separate_targets(original) if args.exact_targets else original
        name = f"{dynamics}-{transform}-{order}"
        if args.agents:
            name = f"{count}-{name}"
        if args.case:
            name = f"{topology}-{name}"
        result = run(args.executable.resolve(), output, name, order, transform,
                     source_scene=scene, original_regions=original)
        if args.smoothing_mode is not None:
            data = (json.loads((output / name / "report.json").read_text(encoding="utf-8"))
                    if "error" not in result else None)
            qualify_smoothing(result, data, args.smoothing_mode, count)
        results.append(result)
        (output / name / "summary.json").write_text(json.dumps(result, indent=2), encoding="utf-8")
        (output / "summary.json").write_text(json.dumps(results, indent=2), encoding="utf-8")
        print(name, result.get("arrived"), result["passed"], flush=True)
    return 0 if all(result["passed"] for result in results) else 1


if __name__ == "__main__":
    raise SystemExit(main())
