"""Keep all fixture failures when a native reporter is unavailable."""
import argparse
import json
import subprocess
import sys
import tempfile
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix="run-", dir=args.output))
    source = Path(__file__).with_name("crowd_arrival_region.py")
    prefix = [sys.executable, str(source), str(work / "missing-native-reporter"),
              str(work / "matrix"), "--agents", "1", "--dynamics", "original"]
    missing = subprocess.run(prefix + ["--smoothing-mode", "3"], capture_output=True,
                             timeout=15, check=False)
    (work / "missing.log").write_bytes(missing.stdout + missing.stderr)
    assert missing.returncode == 1
    summary = next((work / "matrix").glob("run-*/summary.json"))
    rows = json.loads(summary.read_text(encoding="utf-8"))
    assert len(rows) == 6 and all(
        "error" in row and not row["passed"] and not row["configuration_passed"]
        and row["curved_plans"] == 0 for row in rows)
    topologies = subprocess.run(prefix + ["--smoothing-mode", "3", "--case", "doorway64",
                                         "--case", "counterflow64"], capture_output=True,
                                timeout=15, check=False)
    (work / "missing-topologies.log").write_bytes(topologies.stdout + topologies.stderr)
    assert topologies.returncode == 1
    summaries = list((work / "matrix").glob("run-*/summary.json"))
    expanded = next(json.loads(path.read_text(encoding="utf-8")) for path in summaries
                    if path != summary)
    assert len(expanded) == 12 and len({row["case"] for row in expanded}) == 12
    assert all("error" in row and not row["passed"] for row in expanded)
    assert {row["case"].split("-1-")[0] for row in expanded} == {"doorway64", "counterflow64"}
    previous = set((work / "matrix").glob("run-*/summary.json"))
    exact = subprocess.run(prefix + ["--smoothing-mode", "9", "--exact-targets",
                                    "--case", "counterflow64"], capture_output=True,
                           timeout=15, check=False)
    (work / "missing-exact-targets.log").write_bytes(exact.stdout + exact.stderr)
    assert exact.returncode == 1
    exact_summary = next(path for path in (work / "matrix").glob("run-*/summary.json")
                         if path not in previous)
    exact_rows = json.loads(exact_summary.read_text(encoding="utf-8"))
    assert len(exact_rows) == 6 and all("error" in row and not row["passed"]
                                     and not row["configuration_passed"] for row in exact_rows)
    for row in exact_rows:
        folder = exact_summary.parent / row["case"]
        source = json.loads((folder / "scene.json").read_text(encoding="utf-8"))
        original = json.loads((folder / "original-regions.json").read_text(encoding="utf-8"))
        assert all(a["controller"]["arrivalTolerance"] < b["controller"]["arrivalTolerance"]
                   for a, b in zip(source["actors"], original["actors"]))
    refused = subprocess.run(prefix + ["--smoothing-mode", "0"], capture_output=True,
                             timeout=15, check=False)
    (work / "unsupported-family.log").write_bytes(refused.stdout + refused.stderr)
    assert refused.returncode == 2
    print("Missing reporter preserves historical, topology and exact-target failures; unsupported family refused")


if __name__ == "__main__":
    main()
