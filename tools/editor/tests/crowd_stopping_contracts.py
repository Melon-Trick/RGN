"""Replay the retained crowd with the native Studio runner; audit every swept pair."""
import gzip
import hashlib
import json
import math
import random
from pathlib import Path
import subprocess
import sys
import tempfile


def minimum_separation(agents, steps):
    trails = [actor["trail"] for actor in agents]
    if any(len(trail) != steps + 1 for trail in trails):
        raise AssertionError("missing physical observations")
    closest = math.inf
    for i, first in enumerate(trails):
        for second in trails[:i]:
            for tick in range(steps):
                relative = [first[tick][axis] - second[tick][axis] for axis in range(3)]
                change = [(first[tick + 1][axis] - first[tick][axis])
                          - (second[tick + 1][axis] - second[tick][axis]) for axis in range(3)]
                squared = sum(value * value for value in change)
                fraction = max(0., min(1., -sum(a * b for a, b in zip(relative, change)) / squared)) if squared else 0.
                closest = min(closest, sum((a + fraction * b) ** 2 for a, b in zip(relative, change)))
    return math.sqrt(closest)


def main():
    executable, output = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve()
    output.mkdir(parents=True, exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix="crowd-", dir=output))
    fixture = Path(__file__).with_name("fixtures") / "crowd128-stopping.json.gz"
    scene = work / "scene.json"
    scene.write_bytes(gzip.decompress(fixture.read_bytes()))
    source = json.loads(scene.read_text(encoding="utf-8"))
    variant = sys.argv[3] if len(sys.argv) > 3 else "forward"
    if variant == "reverse":
        source["actors"].reverse()
    elif variant.startswith("shuffle-"):
        random.Random(int(variant.split("-")[1])).shuffle(source["actors"])
    elif variant != "forward":
        raise ValueError(f"unknown crowd variant: {variant}")
    if variant != "forward":
        scene.write_text(json.dumps(source), encoding="utf-8")
    report = work / "report.json"
    with (work / "run.log").open("w", encoding="utf-8") as log:
        run = subprocess.run([str(executable), str(scene), str(report), "1800"],
                             stdout=log, stderr=subprocess.STDOUT, timeout=120, check=False)
    data = json.loads(report.read_text(encoding="utf-8"))
    if run.returncode not in (0, 3) or data["navigation"] != "succeeded":
        raise AssertionError(f"native crowd did not arrive: {work}")
    actors = data["agents"]
    assert len(actors) == 128 and all(a["arrival_s"] is not None and a["first_failure"] is None for a in actors)
    for actor, config in zip(actors, source["actors"]):
        limits = config["profile"]
        assert actor["maximum_speed_m_s"] <= limits["maximumSpeed"] + 1e-5
        assert actor["maximum_acceleration_m_s2"] <= max(limits["maximumAcceleration"], limits["maximumDeceleration"]) + 1e-4
        assert actor["maximum_jerk_m_s3"] <= limits["maximumJerk"] + 1e-3
        assert actor["body_checks"] == data["steps"] + 1
    gap = minimum_separation(actors, data["steps"])
    assert gap >= 2 * source["actors"][0]["profile"]["radius"], gap
    summary = {"navigation_passed": True, "variant": variant, "agents": len(actors), "steps": data["steps"],
               "simulation_s": data["simulation_s"], "minimum_swept_separation_m": gap,
               "scene_sha256": hashlib.sha256(scene.read_bytes()).hexdigest(),
               "physics": data["physics"], "report": str(report)}
    (work / "summary.json").write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(summary), flush=True)


if __name__ == "__main__":
    main()
