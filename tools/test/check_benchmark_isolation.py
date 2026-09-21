"""Require timing contracts to run without competing tests in the same CTest run."""

import argparse
import json
from pathlib import Path
import subprocess


def audit(catalog):
    benchmarks = []
    failures = []
    for test in catalog["tests"]:
        properties = {item["name"]: item["value"] for item in test.get("properties", [])}
        if ".benchmark-contract." not in test["name"] and "benchmark" not in properties.get("LABELS", []):
            continue
        benchmarks.append(test["name"])
        # A shared RESOURCE_LOCK only excludes other holders, not ordinary tests.
        if properties.get("RUN_SERIAL") is not True:
            failures.append(test["name"])
    if not benchmarks:
        raise ValueError("No benchmark contracts found")
    return {"passed": not failures, "benchmarks": benchmarks, "not_isolated": failures,
            "scope": "One CTest invocation; external builds/processes must be stopped separately"}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ctest", default="ctest")
    parser.add_argument("--build", type=Path, required=True)
    parser.add_argument("--configuration", default="Release")
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    catalog = json.loads(subprocess.check_output(
        [args.ctest, "--test-dir", str(args.build), "-C", args.configuration, "--show-only=json-v1"],
        text=True, encoding="utf-8", timeout=60))
    result = audit(catalog)
    if args.output:
        args.output.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(result, indent=2))
    return 0 if result["passed"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
