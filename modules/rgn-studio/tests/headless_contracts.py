"""Exercise campaign verdict and evidence guards against the real native runner."""

import hashlib
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "modules/rgn-studio"))

from campaign.evidence import archive_reports
from retained_attempt import RetainedAttempt


def exercise(executable, work):
    source = ROOT / "modules/rgn-studio/examples/campaign/warehouse-chicanes.json"
    prefix = [
        sys.executable,
        str(ROOT / "modules/rgn-studio/headless.py"),
        "--executable",
        str(executable),
    ]
    results = []

    def run(name, arguments, expected):
        completed = subprocess.run(
            prefix + arguments, capture_output=True, timeout=60, check=False
        )
        (work / (name + ".log")).write_bytes(completed.stdout + completed.stderr)
        results.append(
            {"name": name, "command": prefix + arguments, "exit_code": completed.returncode, "expected": expected}
        )
        (work / "cases.json").write_text(json.dumps(results, indent=2), encoding="utf-8")
        if completed.returncode != expected:
            raise AssertionError(f"{name}: {completed.returncode}, expected {expected}")

    successful = work / "arrival"
    run("arrival", [str(source), "--output", str(successful)], 0)
    configured = work / "comfort"
    run("comfort-override", [str(source), "--smoothing", "comfort", "--output", str(configured)], 0)
    configured_input = configured / "scenes" / source.name
    configured_document = json.loads(configured_input.read_text(encoding="utf-8"))
    original_document = json.loads(source.read_text(encoding="utf-8"))
    for actor in original_document["actors"]:
        actor.setdefault("controller", {}).setdefault("motionPlan", {}).setdefault("smoothing", {})["mode"] = 2
    assert configured_document == original_document
    configured_summary = json.loads((configured / "summary.json").read_text(encoding="utf-8"))
    assert configured_summary["cases"][0]["configured_scene_sha256"] == hashlib.sha256(configured_input.read_bytes()).hexdigest()
    summary = successful / "summary.json"
    digest = hashlib.sha256(summary.read_bytes()).hexdigest()
    run("preserve-existing", [str(source), "--output", str(successful)], 2)
    assert hashlib.sha256(summary.read_bytes()).hexdigest() == digest
    run(
        "step-budget",
        [str(source), "--steps", "2", "--output", str(work / "bounded")],
        1,
    )
    bounded = json.loads(
        (work / "bounded/warehouse-chicanes.json").read_text(encoding="utf-8")
    )
    assert bounded["steps"] == 2 and bounded["navigation"] == "incomplete"
    intent = bounded["avoidance_intent_runtime"]["last"]
    assert isinstance(intent["forecast_status"], int)
    assert intent["reactive"]["status"] == "success"
    assert isinstance(intent["reactive"]["agent"], int)
    assert isinstance(intent["reactive"]["iterations"], int)
    policy_path = ROOT / "modules/rgn-studio/campaign/quality-policy.json"
    policy = json.loads(policy_path.read_text(encoding="utf-8"))
    policy["maximum_simulation_s"][source.stem] = 1
    strict = work / "strict-quality.json"
    strict.write_text(json.dumps(policy), encoding="utf-8")
    run(
        "quality-refusal",
        [str(source), "--quality-policy", str(strict), "--output", str(work / "slow")],
        1,
    )
    quality = json.loads((work / "slow/summary.json").read_text(encoding="utf-8"))
    assert quality["cases"][0]["navigation"] == "succeeded"
    assert quality["cases"][0]["quality_failures"] and not quality["passed"]
    manifest = work / "manifest.json"
    item = {
        "id": "warehouse",
        "file": str(source),
        "sha256": "0" * 64,
        "expected": "succeeded",
        "maximum_steps": 18000,
    }
    for name, cases, expected in (
        ("empty", [], 2),
        ("duplicate", [item, item], 2),
        ("changed-source", [item], 1),
    ):
        manifest.write_text(json.dumps({"schema": 1, "maps": cases}), encoding="utf-8")
        run(
            name,
            ["--all", "--manifest", str(manifest), "--output", str(work / name)],
            expected,
        )
    (work / "summary.json").write_text(
        json.dumps({"passed": True, "directory": ".", "cases": results}, indent=2)
        + "\n",
        encoding="utf-8",
    )
    print(
        "Native arrival, bounded run, changed inputs and evidence preservation passed"
    )


def main():
    executable, output = Path(sys.argv[1]).absolute(), Path(sys.argv[2]).absolute()
    with RetainedAttempt(output, archive_reports) as work:
        exercise(executable, work)


if __name__ == "__main__":
    main()
