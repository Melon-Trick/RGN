"""Run editable scenes through the exact Navigation Studio native runner."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import subprocess
import tempfile
import time
from pathlib import Path

from campaign.quality import evaluate

SMOOTHING_MODES = {
    "linear": 0, "hermite": 1, "coordinate-hermite": 2, "catmull-rom": 3,
    "gradient-hermite": 4, "gradient-catmull-rom": 5, "coordinate-catmull-rom": 6,
    "coordinate-polyline": 7, "gradient-polyline": 8,
    "natural-spline": 9, "coordinate-natural-spline": 10, "gradient-natural-spline": 11,
    "rounded": 1, "comfort": 2,  # Historical CLI aliases.
}

ROOT = Path(__file__).resolve().parents[2]


def executable():
    suffix = ".exe" if os.name == "nt" else ""
    hosts = (
        ["Windows/editor-headless", "Windows/native-dev", "Windows/editor"]
        if os.name == "nt"
        else [
            "Linux/editor-headless",
            "Linux/native-performance",
            "Linux/editor",
            "Darwin/editor-headless",
            "Darwin/editor",
        ]
    )
    for host in hosts:
        candidate = (
            ROOT
            / "build"
            / host
            / "tools/editor"
            / ("beyond-the-stars.editor-report" + suffix)
        )
        if candidate.is_file():
            return candidate
    raise FileNotFoundError("Build beyond-the-stars.editor-report or pass --executable")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("scene", type=Path, nargs="?")
    parser.add_argument("--all", action="store_true", help="Run all 24 catalog scenes")
    parser.add_argument(
        "--manifest",
        type=Path,
        default=ROOT / "tools/editor/examples/campaign/manifest.json",
    )
    parser.add_argument("--executable", type=Path)
    parser.add_argument("--output", type=Path)
    parser.add_argument("--steps", type=int, default=18000)
    parser.add_argument("--timeout", type=float, default=180)
    parser.add_argument("--quality-policy", type=Path)
    parser.add_argument("--smoothing", choices=tuple(SMOOTHING_MODES),
                        help="Override every actor's smoothing mode and retain the editable input")
    args = parser.parse_args()
    if bool(args.scene) == args.all:
        parser.error("Choose one scene or --all")
    if not 0 <= args.steps <= 100000 or args.timeout <= 0:
        parser.error("Invalid step/time budget")
    program = (args.executable or executable()).resolve()
    policy_path = args.quality_policy
    if args.all and policy_path is None:
        policy_path = Path(__file__).parent / "campaign/quality-policy.json"
    policy = json.loads(policy_path.read_text(encoding="utf-8")) if policy_path else None
    if args.all:
        catalog = json.loads(args.manifest.read_text(encoding="utf-8"))
        if catalog["schema"] != 1:
            parser.error("Unsupported manifest")
        cases = [
            dict(item, path=args.manifest.parent / item["file"])
            for item in catalog["maps"]
        ]
        if not cases or len({case["id"] for case in cases}) != len(cases):
            parser.error("The manifest must contain distinct, nonempty cases")
    else:
        cases = [
            {
                "id": args.scene.stem,
                "path": args.scene.resolve(),
                "expected": "succeeded",
                "maximum_steps": args.steps,
            }
        ]
    if args.output is None:
        parent = ROOT / "build/editor-campaign"
        parent.mkdir(parents=True, exist_ok=True)
        args.output = Path(tempfile.mkdtemp(prefix="run-", dir=parent))
    if args.output.exists() and any(args.output.iterdir()):
        parser.error("Choose an empty output directory; previous evidence is preserved")
    args.output.mkdir(parents=True, exist_ok=True)
    print(f"Reports: {args.output.resolve()}", flush=True)
    summary = {
        "schema": 1,
        "executable": str(program),
        "executable_sha256": hashlib.sha256(program.read_bytes()).hexdigest(),
        "passed": False,
        "cases": [],
        "quality_policy": policy,
        "smoothing_override": args.smoothing,
    }
    summary_path = args.output / "summary.json"

    def save():
        temporary = summary_path.with_suffix(".tmp")
        temporary.write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
        temporary.replace(summary_path)

    save()
    for case in cases:
        source = case["path"].resolve()
        digest = hashlib.sha256(source.read_bytes()).hexdigest()
        if case.get("sha256", digest) != digest:
            raise ValueError(f"Changed scene: {source}")
        destination = (args.output / (case["id"] + ".json")).resolve()
        row = {
            "id": case["id"],
            "scene": str(source),
            "scene_sha256": digest,
            "passed": False,
        }
        command = [
            str(program),
            str(source),
            str(destination),
            str(case["maximum_steps"]),
            "--debug",
        ]
        if args.smoothing is not None:
            document = json.loads(source.read_text(encoding="utf-8"))
            mode = SMOOTHING_MODES[args.smoothing]
            for actor in document["actors"]:
                actor.setdefault("controller", {}).setdefault("motionPlan", {}).setdefault("smoothing", {})["mode"] = mode
            inputs = args.output / "scenes"
            inputs.mkdir(exist_ok=True)
            configured = inputs / (case["id"] + ".json")
            configured.write_text(json.dumps(document, indent=2) + "\n", encoding="utf-8")
            command[1] = str(configured.resolve())
            row["configured_scene_sha256"] = hashlib.sha256(configured.read_bytes()).hexdigest()
        row["command"] = command
        started = time.perf_counter()
        try:
            with (args.output / (case["id"] + ".log")).open("wb") as log:
                run = subprocess.run(
                    command,
                    stdout=log,
                    stderr=subprocess.STDOUT,
                    timeout=args.timeout,
                    check=False,
                )
            row["exit_code"] = run.returncode
            report = json.loads(destination.read_text(encoding="utf-8"))
            row.update(
                navigation=report["navigation"],
                simulation_s=report["simulation_s"],
                build_ms=report["build_ms"],
                agents=[
                    {
                        k: v
                        for k, v in a.items()
                        if k not in ("route", "trail", "action_guides", "corridor")
                    }
                    for a in report["agents"]
                ],
            )
            row["passed"] = (
                run.returncode == 3
                and report["navigation"] == case["expected"]
                and not any(a["first_failure"] for a in report["agents"])
            )
            if policy:
                row["quality_failures"] = evaluate(report, case["id"], policy)
                row["passed"] = row["passed"] and not row["quality_failures"]
        except (subprocess.TimeoutExpired, OSError, ValueError, KeyError) as error:
            row["error"] = str(error)
        row["elapsed_s"] = time.perf_counter() - started
        summary["cases"].append(row)
        save()
        print(
            f"{case['id']}: {'PASS' if row['passed'] else 'FAIL'} ({row['elapsed_s']:.2f}s)",
            flush=True,
        )
    summary["passed"] = all(row["passed"] for row in summary["cases"])
    save()
    return 0 if summary["passed"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
