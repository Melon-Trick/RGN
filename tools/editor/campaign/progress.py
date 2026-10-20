"""Read-only cohort progress contracts, independent of report I/O."""
import math

from .outcomes import assess_outcome_progress


def compare_reports(reference: dict, candidate: dict) -> dict:
    """Compare the same authored configuration; never accept an implicit policy change."""
    if reference["scene"] != candidate["scene"]:
        raise ValueError("progress comparison requires identical scene configurations")
    return compare_cohort_progress(reference, candidate)


def compare_cohort_progress(reference: dict, candidate: dict) -> dict:
    """Pin cohorts/clocks, then preserve both observables for every participant.

    This lower-level observation contract does NOT establish scene/configuration
    equivalence. Cross-policy callers must independently prove and record their
    permitted input differences; raw reports stay unchanged. Use compare_reports
    when identical authored configuration is required.

    Preserve every reference participant's arrival event and observed terminal;
    another participant's gain cannot compensate for either loss. Configured
    indices identify actors, independently of report row order or display names.

    With A/B configured slots, e/f enabled slots and n/m emitted rows, read-only
    comparison costs O(A+B+n+m) expected time and O(e+f+n+m) auxiliary storage,
    including malformed cohorts; matching valid cohorts simplify storage to
    O(n+m). Reuse validated candidate indices, scan reference rows once and emit
    each loss by configured scene order. Dictionary
    lookups have expected O(1) cost, not a worst-case constant guarantee. At most
    O(e+f+n+m) extra references/indices are retained; no input rows are copied or
    mutated. File parsing, serialization/destruction and native execution are
    separate; neither this gate nor aggregate counts certify safety/navigation.
    """
    for report in (reference, candidate):
        if (type(report["steps"]) is not int or report["steps"] <= 0
                or type(report["simulation_s"]) not in (int, float)
                or not math.isfinite(report["simulation_s"]) or report["simulation_s"] <= 0):
            raise ValueError("progress comparison requires finite positive observation horizons")
    if (reference["steps"] != candidate["steps"]
            or reference["simulation_s"] != candidate["simulation_s"]):
        raise ValueError("progress comparison requires the same observation horizon")
    configured = []
    for report in (reference, candidate):
        actors = report["scene"]["actors"]
        if any(type(actor["enabled"]) is not bool for actor in actors):
            raise ValueError("configured cohort membership must be boolean")
        configured.append({i for i, actor in enumerate(actors) if actor["enabled"]})
    if configured[0] != configured[1]:
        raise ValueError("progress comparison requires identical configured cohorts")
    expected = configured[0]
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


