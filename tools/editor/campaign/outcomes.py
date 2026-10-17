"""Independent event and end-state counts from emitted Studio actor rows."""
from collections.abc import Mapping, Sequence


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
        recorded = actor["arrival_s"] is not None
        arrived += recorded
        if "terminal_observed" not in actor:
            complete = False
            continue
        terminal = actor["terminal_observed"]
        if type(terminal) is not bool:
            raise ValueError("terminal_observed must be a native boolean")
        observed += terminal
        without_arrival += terminal and not recorded
    return {"arrived": arrived,
            "observed_terminals": observed if complete else None,
            "terminal_without_arrival": without_arrival if complete else None,
            "nonterminal": len(actors) - observed if complete else None}
