"""Exercise discrete route rejoining after crowd displacement near a Ground hole."""
import argparse
import json
from pathlib import Path
import tempfile

from crowd_arrival_region import fixture
from crowd_matrix import run


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    output = Path(tempfile.mkdtemp(prefix="run-", dir=args.output))
    results = []
    for dynamics in ("original", "slower", "faster"):
        for transform in ("identity", "quarter-turn"):
            for order in ("forward", "reverse", "shuffle-19"):
                scene = fixture(dynamics == "slower", count=8)
                if dynamics == "faster":
                    for actor in scene["actors"]:
                        actor["profile"].update(maximumSpeed=4.5, maximumAcceleration=12.,
                                                maximumDeceleration=18., maximumJerk=96.)
                name = f"{dynamics}-{transform}-{order}"
                result = run(args.executable.resolve(), output, name, order, transform,
                             source_scene=scene)
                results.append(result)
                (output / "summary.json").write_text(json.dumps(results, indent=2), encoding="utf-8")
                print(name, result.get("arrived"), result["passed"], flush=True)
    return 0 if all(result["passed"] for result in results) else 1


if __name__ == "__main__":
    raise SystemExit(main())
