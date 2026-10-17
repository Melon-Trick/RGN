"""Compare observed progress at a shared horizon; safety/native verdicts stay separate."""
import argparse
import json
import math
from pathlib import Path

from campaign.outcomes import assess_outcome_progress


def compare_reports(reference: dict, candidate: dict) -> dict:
    """Pin complete cohorts and clocks before the shared count comparison.

    Offline reports are already decoded: scene equality costs O(G), cohort checks
    O(n+m) time and O(n+m) index storage for scene size G and n/m actor rows.
    The scalar assessment remains O(1) auxiliary space; this enclosing identity
    check does not. File parsing/serialization and native execution are separate.
    """
    if reference["scene"] != candidate["scene"]:
        raise ValueError("progress comparison requires identical scene configurations")
    for report in (reference, candidate):
        if (type(report["steps"]) is not int or report["steps"] <= 0
                or type(report["simulation_s"]) not in (int, float)
                or not math.isfinite(report["simulation_s"]) or report["simulation_s"] <= 0):
            raise ValueError("progress comparison requires finite positive observation horizons")
    if (reference["steps"] != candidate["steps"]
            or reference["simulation_s"] != candidate["simulation_s"]):
        raise ValueError("progress comparison requires the same observation horizon")
    if any(type(actor["enabled"]) is not bool for actor in reference["scene"]["actors"]):
        raise ValueError("configured cohort membership must be boolean")
    expected = {i for i, actor in enumerate(reference["scene"]["actors"]) if actor["enabled"]}
    for report in (reference, candidate):
        indices = [actor["index"] for actor in report["agents"]]
        if (any(type(index) is not int for index in indices)
                or len(indices) != len(expected) or set(indices) != expected):
            raise ValueError("progress comparison requires the complete configured cohort")
    return {"scope": "observed progress only",
            **assess_outcome_progress(reference["agents"], candidate["agents"]),
            "native_navigation": [reference["navigation"], candidate["navigation"]]}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    try:
        reports = [json.loads(path.read_text(encoding="utf-8"))
                   for path in (args.reference, args.candidate)]
        result = compare_reports(*reports)
    except (KeyError, TypeError, ValueError, OSError) as error:
        parser.error(str(error))
    text = json.dumps(result, indent=2, allow_nan=False) + "\n"
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(text, encoding="utf-8")
    print(text, end="")
    return 0 if result["passed"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
