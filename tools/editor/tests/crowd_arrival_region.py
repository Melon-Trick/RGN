"""Keep discrete final-region arrival under Ground crowd interactions."""
import argparse
import json
from pathlib import Path
import tempfile

from crowd_matrix import run
from crowd_scenarios import generate


def fixture(slower):
    scene = generate("island64")
    actors = scene["actors"]
    count = 4
    scene["actors"] = [actors[round(index * (len(actors) - 1) / (count - 1))]
                       for index in range(count)]
    scene["name"] = "Trou · quatre participants · région finale"
    if slower:
        for actor in scene["actors"]:
            actor["profile"].update(maximumSpeed=2., maximumAcceleration=4.,
                                     maximumDeceleration=6., maximumJerk=32.)
    return scene


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    output = Path(tempfile.mkdtemp(prefix="run-", dir=args.output))
    results = []
    for slower in (False, True):
        for transform in ("identity", "quarter-turn"):
            for order in ("forward", "reverse", "shuffle-19"):
                name = f"{'slower' if slower else 'original'}-{transform}-{order}"
                result = run(args.executable.resolve(), output, name, order, transform,
                             source_scene=fixture(slower))
                results.append(result)
                (output / "summary.json").write_text(json.dumps(results, indent=2), encoding="utf-8")
                print(name, result.get("arrived"), result["passed"], flush=True)
    return 0 if all(result["passed"] for result in results) else 1


if __name__ == "__main__":
    raise SystemExit(main())
