"""Exercise the opt-in Studio transaction through real native controller/physical steps."""
import argparse
import json
from pathlib import Path
import tempfile

from crowd_matrix import run
from crowd_scenarios import configure, generate


def fixture(scale):
    scene = configure(generate("ring64"), 3)
    scene["arrival_placement"] = dict(enabled=True, allow_rested_retarget=True,
                                      algorithm="tangent_grid")
    for actor, start in zip(scene["actors"], ((-1., 0., 0.), (1., 0., 0.), (0., 1.5, 0.))):
        actor["start"] = [coordinate * scale for coordinate in start]
        actor["goal"] = [0., 0., 0.]
        actor["profile"].update(radius=.2 * scale, height=.4 * scale)
        actor["controller"].update(arrivalTolerance=4. * scale, waypointTolerance=.1 * scale)
    return scene


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    output = Path(tempfile.mkdtemp(prefix="run-", dir=args.output))
    rows = []
    for scale in (.5, 1., 2.):
        for pose in ("identity", "quarter-turn"):
            for order in ("forward", "reverse"):
                key = f"rested-{scale}-{pose}-{order}"
                scene = fixture(scale)
                row = run(args.executable.resolve(), output, key, order, pose,
                          source_scene=scene, original_regions=scene, maximum_steps=120)
                report = json.loads((output / key / "report.json").read_text(encoding="utf-8"))
                proposal = report.get("rested_retarget", {})
                row["cohort_published"] = (proposal.get("publications") == 1
                                            and proposal.get("endpoints") == 3
                                            and all(a.get("rested_retargeted")
                                                    for a in report["agents"]))
                row["passed"] &= row["cohort_published"]
                rows.append(row)
                (output / "summary.json").write_text(json.dumps(rows, indent=2), encoding="utf-8")
                print(key, row["passed"], proposal, flush=True)
    return 0 if all(row["passed"] for row in rows) else 1


if __name__ == "__main__":
    raise SystemExit(main())
