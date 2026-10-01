"""Replay the retained crowd with the native Studio runner; audit every swept pair."""
import gzip
import hashlib
import json
import random
from pathlib import Path
import subprocess
import sys
import tempfile

from crowd_audit import audit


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
    checked = audit(data, source)
    assert checked["safety_passed"], checked
    assert checked["minimum_swept_clearance_m"] >= 0, checked
    gap = checked["minimum_swept_clearance_m"] + 2 * source["actors"][0]["profile"]["radius"]
    summary = {"navigation_passed": True, "variant": variant, "agents": len(actors), "steps": data["steps"],
               "simulation_s": data["simulation_s"], "minimum_swept_separation_m": gap,
               "scene_sha256": hashlib.sha256(scene.read_bytes()).hexdigest(),
               "physics": data["physics"], "report": str(report)}
    (work / "summary.json").write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(summary), flush=True)


if __name__ == "__main__":
    main()
