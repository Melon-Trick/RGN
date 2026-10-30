"""Require explicit Studio refusal when authored Volume graphs exceed their quota."""
import argparse
import json
from pathlib import Path
import subprocess
import tempfile

from coordination_maps import map_scenario


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("scenes", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    output = Path(tempfile.mkdtemp(prefix="run-", dir=args.output))
    rows = []
    for name in ("flight-offset-rings", "flight-shaft"):
        authored = json.loads((args.scenes / (name + ".json")).read_text(encoding="utf-8"))
        for algorithm in (0, 1):
            for reverse in (False, True):
                key = f"{name}-{algorithm}-{reverse}"
                scene = map_scenario(authored, algorithm, reverse)
                work = output / key
                work.mkdir()
                source, report = work / "scene.json", work / "report.json"
                source.write_text(json.dumps(scene) + "\n", encoding="utf-8")
                command = [str(args.executable.resolve()), str(source), str(report), "1800"]
                with (work / "run.log").open("w", encoding="utf-8") as log:
                    process = subprocess.run(command, stdout=log, stderr=subprocess.STDOUT,
                                             timeout=120, check=False)
                data = json.loads(report.read_text(encoding="utf-8"))
                failures = []
                if process.returncode != 1 or data["navigation"] != "failed" or data["steps"] != 0:
                    failures.append("capacity refusal did not stop before movement")
                if data["formation"]["assignments"] or data["reservations"]["catalog_result"]["prepared_routes"]:
                    failures.append("refused group published routes or assignments")
                if len(data["agents"]) != len(scene["actors"]):
                    failures.append("capacity report omitted participants")
                for actor, config in zip(data["agents"], scene["actors"]):
                    info, failure = actor["incremental"], actor["first_failure"]
                    if (info["status"] != 4 or info["nodes"] != 0
                            or info["settings"] != config["incremental"]
                            or not failure or failure["code"] != "route_budget_exceeded"):
                        failures.append("fine graph quota was hidden or changed")
                row = {"name": key, "command": command, "passed": not failures,
                       "expected": "budgetExceeded before movement", "failures": failures}
                rows.append(row)
                (output / "summary.json").write_text(json.dumps(rows, indent=2) + "\n", encoding="utf-8")
                print(key, row["passed"], flush=True)
    return 0 if all(row["passed"] for row in rows) else 1


if __name__ == "__main__":
    raise SystemExit(main())
