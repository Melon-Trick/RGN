"""Compare observed progress at a shared horizon; safety/native verdicts stay separate."""
import argparse
import json
import math
from pathlib import Path

from campaign.outcomes import assess_outcome_progress


def compare_reports(reference: dict, candidate: dict) -> dict:
    """Pin cohorts/clocks, then preserve both observables for every participant.

    Preserve every reference participant's arrival event and observed terminal;
    another participant's gain cannot compensate for either loss. Configured
    indices identify actors, independently of report row order or display names.

    For decoded reports, the former aggregate gate costs O(G+n+m) expected time
    and O(n+m) index storage (scene size G, n/m actor rows). Participant checks
    retain that bound: reuse validated candidate indices in a dictionary, scan
    reference rows once, and emit each loss by configured scene order. Dictionary
    lookups have expected O(1) cost, not a worst-case constant guarantee. At most
    O(n+m) extra references/indices are retained; no input rows are copied or
    mutated. File parsing, serialization/destruction and native execution are
    separate; neither this gate nor aggregate counts certify safety/navigation.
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
    cohorts = []
    for report in (reference, candidate):
        indices = [actor["index"] for actor in report["agents"]]
        if (any(type(index) is not int for index in indices)
                or len(indices) != len(expected) or set(indices) != expected):
            raise ValueError("progress comparison requires the complete configured cohort")
        cohorts.append({actor["index"]: actor for actor in report["agents"]})
    assessment = assess_outcome_progress(reference["agents"], candidate["agents"])
    before, after = cohorts
    losses = {"arrived": [], "observed_terminals": []}
    for index, actor in enumerate(reference["scene"]["actors"]):
        if not actor["enabled"]:
            continue
        if before[index]["arrival_s"] is not None and after[index]["arrival_s"] is None:
            losses["arrived"].append(index)
        if before[index]["terminal_observed"] and not after[index]["terminal_observed"]:
            losses["observed_terminals"].append(index)
    assessment["regressions"] = [field for field, indices in losses.items() if indices]
    assessment["passed"] = not assessment["regressions"]
    return {"scope": "observed progress only",
            **assessment,
            "lost_arrivals": losses["arrived"],
            "lost_terminals": losses["observed_terminals"],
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
