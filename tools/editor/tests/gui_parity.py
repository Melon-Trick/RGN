"""Replay real catalog scenes in both executables and compare their native reports."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
TIMINGS = {
    "build_ms",
    "build_phases_ms",
    "ground_stages_ns",
    "last_step_ms",
    "last_audit_ms",
}


def behavior(report):
    """Only wall-clock timings are excluded; positions, failures and settings are exact."""
    result = {key: value for key, value in report.items() if key not in TIMINGS}
    result["agents"] = [
        {key: value for key, value in agent.items() if key != "query_ms"}
        for agent in result["agents"]
    ]
    if "formation" in result:
        result["formation"] = {
            key: value for key, value in result["formation"].items()
            if key != "calculation_ms"
        }
    if "reservations" in result:
        result["reservations"] = {
            key: value for key, value in result["reservations"].items()
            if key != "recovery_ms"
        }
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-directory", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument(
        "--manifest",
        type=Path,
        default=ROOT / "tools/editor/examples/campaign/manifest.json",
    )
    parser.add_argument(
        "--case", action="append", help="Select IDs; default is the complete catalog"
    )
    parser.add_argument("--timeout", type=float, default=240)
    args = parser.parse_args()
    if args.output.exists() and any(args.output.iterdir()):
        parser.error("Choose an empty output directory")
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    suffix = ".exe" if os.name == "nt" else ""
    binaries = {
        name: args.build_directory.resolve()
        / "tools/editor"
        / ("beyond-the-stars.editor" + tail + suffix)
        for name, tail in (("gui", ""), ("headless", "-report"))
    }
    catalog = json.loads(args.manifest.read_text(encoding="utf-8"))["maps"]
    if args.case and not set(args.case) <= {case["id"] for case in catalog}:
        parser.error("Unknown catalog case")
    summary = {
        "schema": 1,
        "passed": False,
        "comparison": "exact_except_wall_clock_timings",
        "binaries": {
            key: {
                "path": str(path),
                "sha256": hashlib.sha256(path.read_bytes()).hexdigest(),
            }
            for key, path in binaries.items()
        },
        "cases": [],
    }
    for case in catalog:
        if args.case and case["id"] not in args.case:
            continue
        scene = (args.manifest.parent / case["file"]).resolve()
        if hashlib.sha256(scene.read_bytes()).hexdigest() != case["sha256"]:
            raise ValueError(f"Changed scene: {scene}")
        row = {
            "id": case["id"],
            "scene_sha256": case["sha256"],
            "passed": False,
            "runs": {},
        }
        reports = {}
        try:
            for name, binary in binaries.items():
                report = output / f"{case['id']}-{name}.json"
                command = [str(binary), str(scene)]
                if name == "gui":
                    command += [
                        "--steps",
                        str(case["maximum_steps"]),
                        "--report",
                        str(report),
                        "--capture",
                        str(output / f"{case['id']}.ppm"),
                        "--view",
                        "navigation",
                    ]
                else:
                    command += [str(report), str(case["maximum_steps"]), "--debug"]
                with (output / f"{case['id']}-{name}.log").open("wb") as log:
                    run = subprocess.run(
                        command,
                        stdout=log,
                        stderr=subprocess.STDOUT,
                        timeout=args.timeout,
                        check=False,
                    )
                row["runs"][name] = {"command": command, "exit_code": run.returncode}
                if run.returncode not in ((0,) if name == "gui" else (1, 3)):
                    raise ValueError(f"{name} exited {run.returncode}")
                reports[name] = json.loads(report.read_text(encoding="utf-8"))
            row["passed"] = behavior(reports["gui"]) == behavior(reports["headless"])
            row["navigation"] = reports["headless"]["navigation"]
            row["steps"] = reports["headless"]["steps"]
            row["different_fields"] = [
                key
                for key in behavior(reports["headless"])
                if behavior(reports["headless"])[key]
                != behavior(reports["gui"]).get(key)
            ]
        except (OSError, ValueError, subprocess.TimeoutExpired) as error:
            row["error"] = str(error)
        summary["cases"].append(row)
        (output / "summary.json").write_text(
            json.dumps(summary, indent=2) + "\n", encoding="utf-8"
        )
        print(
            f"{case['id']}: parity {'PASS' if row['passed'] else 'FAIL'}; navigation {row.get('navigation', 'unknown')}",
            flush=True,
        )
    summary["passed"] = bool(summary["cases"]) and all(
        row["passed"] for row in summary["cases"]
    )
    (output / "summary.json").write_text(
        json.dumps(summary, indent=2) + "\n", encoding="utf-8"
    )
    return 0 if summary["passed"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
