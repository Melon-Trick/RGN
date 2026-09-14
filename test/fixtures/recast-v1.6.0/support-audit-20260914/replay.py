"""Replay the strict sample audit, preserving failures and native route captures.

Linux/WSL: python3 replay.py --output /tmp/ground-support-audit
The exit status is nonzero while any strict audit fails. This is not a timing gate.
"""

import argparse
import hashlib
import json
from pathlib import Path
import subprocess


def main():
    root = Path(__file__).resolve().parents[4]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", type=Path, default=root / "build/Linux/native-performance")
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    executable = args.build.resolve() / "native/tests/beyond-the-stars.ground-corpus"
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    if any(output.iterdir()):
        parser.error("output must be empty: preserve previous failures")
    sha256 = lambda path: hashlib.sha256(path.read_bytes()).hexdigest()
    rows = []
    for mesh in ("dungeon", "nav_test", "undulating"):
        fixture = root / f"test/fixtures/recast-v1.6.0/{mesh}.obj"
        for mode in ("walk", "links"):
            command = [str(executable), str(fixture), "64", mode, "42",
                       str(output / f"{mesh}-{mode}"), "--audit-support"]
            result = subprocess.run(command, cwd=root, capture_output=True, text=True,
                                    timeout=600, check=False)
            (output / f"{mesh}-{mode}.log").write_text(
                result.stdout + result.stderr, encoding="utf-8")
            summaries = [dict(token.split("=", 1) for token in line.split())
                         for line in result.stdout.splitlines() if line.startswith("mesh=")]
            complete = len(summaries) == 2 and all(int(row["queries"]) == 128 for row in summaries)
            historical = complete and all(int(row[key]) == 0 for row in summaries for key in
                                         ("lost_routes", "malformed_routes", "unsupported_origins", "query_errors"))
            passed = historical and result.returncode == 0 and all(
                int(row["unsupported_points"]) == 0 for row in summaries)
            rows.append(dict(mesh=mesh, mode=mode, command=command, exit_code=result.returncode,
                             fixture_sha256=sha256(fixture), summaries=summaries,
                             historical_contracts_passed=historical, passed=passed))
            print(f"{mesh} {mode}: historical={historical} strict={passed}", flush=True)
    report = dict(passed=all(row["passed"] for row in rows), configurations=rows,
                  base_commit=subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=root, text=True).strip(),
                  executable_sha256=sha256(executable),
                  sources={name: sha256(root / name) for name in (
                      "native/tests/ground_corpus_tests.cpp", "native/tests/ground_path_support.h",
                      "native/tests/ground_path_support_tests.cpp", "native/tests/ground_path_evidence.h")})
    (output / "audit.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    return 0 if report["passed"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
