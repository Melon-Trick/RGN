"""Recompute the necessary terminal-packing condition from captured float values."""
import itertools
import json
import math
from pathlib import Path

rows = json.loads(Path(__file__).with_name("terminal-packing.json").read_text(encoding="utf-8"))
for row in rows:
    candidates = row["terminal_candidates"]
    radii = row["effective_reserved_radii_m"]
    choices = [[c for c in candidates if c["agent"] == index] for index in range(len(radii))]
    assert all(choices)
    combinations = feasible = 0
    best = -math.inf
    for assignment in itertools.product(*choices):
        combinations += 1
        gap = min(math.dist(a["position"], b["position"]) - radii[i] - radii[j]
                  for i, a in enumerate(assignment) for j, b in enumerate(assignment[:i]))
        feasible += gap >= 0
        best = max(best, gap)
    assert combinations == row["assignments_enumerated"]
    assert feasible == row["terminal_nonoverlap_assignments"] == 0
    assert best == row["best_minimum_terminal_clearance_m"]
    print(row["case"], combinations, "assignments; no disjoint terminal combination")
