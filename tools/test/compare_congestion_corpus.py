"""Compare native congestion exports without allowing failed cases to be replaced."""

import argparse
import csv
import json
import math
from pathlib import Path


ENDPOINTS = ("start_x", "start_y", "start_z", "goal_x", "goal_y", "goal_z")


def load(root):
    rows = {}
    for path in sorted(root.glob("*-congestion-phase*-*.csv")):
        with path.open(encoding="utf-8", newline="") as source:
            for row in csv.DictReader(source):
                key = (path.name, int(row["case"]))
                if key in rows:
                    raise ValueError(f"duplicate case: {key}")
                rows[key] = row
    return rows


def compare(before, after, expected_cases, required_recoveries):
    if len(before) != expected_cases or before.keys() != after.keys():
        raise ValueError("corpus samples changed or disappeared")
    cases = []
    for key, old in sorted(before.items()):
        new = after[key]
        if any(old[field] != new[field] for field in ENDPOINTS):
            raise ValueError(f"requested endpoints changed: {key}")
        old_status, status = int(old["status"]), int(new["status"])
        old_cost, cost = float(old["cost"]), float(new["cost"])
        if old_status not in (0, 4) or status != 0 or not math.isfinite(cost) or cost <= 0:
            raise ValueError(f"expected a complete successful native path: {key}")
        if old_status == 0 and cost > old_cost * 1.0001:
            raise ValueError(f"previously successful path cost increased: {key}: {old_cost} -> {cost}")
        cases.append({"file": key[0], "case": key[1], "before_status": old_status,
                      "after_status": status, "before_cost": old_cost, "after_cost": cost,
                      "query_ms": float(new["query_ms"])})
    recovered = sum(case["before_status"] == 4 for case in cases)
    if recovered < required_recoveries:
        raise ValueError("missing required budget-refusal recoveries")
    return {"passed": True, "cases": cases, "total": len(cases), "recovered": recovered,
            "before_success": len(cases) - recovered, "after_success": len(cases),
            "timing_comparison": "diagnostic only; use the isolated native regression gate"}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before", type=Path)
    parser.add_argument("after", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--expected-cases", type=int, default=96)
    parser.add_argument("--required-recoveries", type=int, default=16)
    args = parser.parse_args()
    result = compare(load(args.before), load(args.after), args.expected_cases, args.required_recoveries)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(f"{result['before_success']}/{result['total']} -> {result['after_success']}/{result['total']}; "
          f"{result['recovered']} recovered; no substituted samples or increased successful costs")


if __name__ == "__main__":
    main()
