"""Independent event and end-state counts from emitted Studio actor rows."""
from collections.abc import Mapping, Sequence

from .serialization_keys import ReportFields


def summarize_outcomes(actors: Sequence[Mapping]) -> dict:
    """Keep arrival events distinct from terminal observations, without changing verdicts.

    arrival_s is the recorded event and remains the historical `arrived` count.
    terminal_observed describes the final parked/rest state: it can be true after
    an earlier failure, with no arrival event. Missing legacy observations remain
    unknown; malformed observations are refused. Counts cover exactly the supplied
    rows, so the caller still validates cohort cardinality, safety and navigation.
    One read-only pass costs O(n) time and O(1) additional storage; no rows escape.
    """
    arrived = observed = without_arrival = 0
    complete = True
    for actor in actors:
        recorded = actor[ReportFields.arrival_s] is not None
        arrived += recorded
        if ReportFields.terminal_observed not in actor:
            complete = False
            continue
        terminal = actor[ReportFields.terminal_observed]
        if type(terminal) is not bool:
            raise ValueError("terminal_observed must be a native boolean")
        observed += terminal
        without_arrival += terminal and not recorded
    return {"arrived": arrived,
            "observed_terminals": observed if complete else None,
            "terminal_without_arrival": without_arrival if complete else None,
            "nonterminal": len(actors) - observed if complete else None}


def assess_outcome_progress(reference: Sequence[Mapping], candidate: Sequence[Mapping]) -> dict:
    """Reject lost arrival events or terminal states, independently of safety.

    Callers pin the same cohort, authored configuration and observation horizon;
    equal cardinality alone cannot establish those identities. Empty cohorts and
    legacy reports without complete terminal evidence cannot qualify progression.
    A gain in one observable never compensates for a loss in the other. Failure
    records and native verdicts remain unchanged; a safe stop is not an arrival.

    For decoded report lists/dictionaries, two read-only summaries cost O(n+m)
    time and O(1) auxiliary storage for n/m actor rows. The fixed result dictionaries
    and at most two field names retain
    no input rows. Native replay, scene identity checks and report parsing are
    separate from this comparison; no solver or collision check runs here.
    """
    if not reference or len(reference) != len(candidate):
        raise ValueError("progress comparison requires equal nonempty cohorts")
    before, after = summarize_outcomes(reference), summarize_outcomes(candidate)
    if before["observed_terminals"] is None or after["observed_terminals"] is None:
        raise ValueError("progress comparison requires complete terminal observations")
    regressions = [field for field in ("arrived", "observed_terminals")
                   if after[field] < before[field]]
    return {"passed": not regressions, "reference": before, "candidate": after,
            "regressions": regressions}
