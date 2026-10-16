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
    refused = subprocess.run(prefix + ["--smoothing-mode", "0"], capture_output=True,
                             timeout=15, check=False)
    (work / "unsupported-family.log").write_bytes(refused.stdout + refused.stderr)
    assert refused.returncode == 2
    print("Missing reporter preserves six failed cases; unsupported fitting campaign refused")


if __name__ == "__main__":
    main()
