"""Compare native receipts using the existing regression resource/equality rules."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[4]
sys.path.insert(0, str(ROOT / "tools/test"))
from regression.core import compare_metrics


def rows(path):
    with path.open(encoding="utf-8", newline="") as stream:
        return list(csv.DictReader(stream))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("reference", "configured", "ees", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    before, after, estimated = (rows(path) for path in
                                (args.reference, args.configured, args.ees))
    assert len(before) == len(after) == len(estimated) == 3456
    rules = {"timing_pattern": r"_ms$", "resource_pattern": r"_(work|nodes|peak)$"}
    checked = sum(compare_metrics(first, second, rules) for first, second in zip(before, after))
    assert before == after, "Historical configured receipt changed"
    aggregates = {}
    for label, corpus in (("configured", after), ("ees", estimated)):
        aggregates[label] = {}
        for prefix in ("minimal", "optimized"):
            aggregates[label][prefix] = {
                "work": sum(int(row[prefix + "_work"]) for row in corpus),
                "nodes": sum(int(row[prefix + "_nodes"]) for row in corpus),
                "maximum_peak_bytes": max(int(row[prefix + "_peak"]) for row in corpus),
            }
    result = {"passed": True, "pairs": len(before), "checked_metrics": checked,
              "default_rows_identical": True, "CPU_qualification": False,
              "mode_comparison_is_diagnostic": True, "aggregates": aggregates,
              "input_sha256": {str(path): hashlib.sha256(path.read_bytes()).hexdigest()
                               for path in (args.reference, args.configured, args.ees)}}
    args.output.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
