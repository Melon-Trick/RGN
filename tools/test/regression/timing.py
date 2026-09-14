"""Bounded paired measurements with same-reference controls; no automatic retries."""

import os
import math
import platform
import statistics
import sys
import time

from .core import compare_metrics, parse_metrics, relative_timing_check


def environment():
    result = {"system": platform.system(), "release": platform.release(),
              "machine": platform.machine(), "processor": platform.processor(),
              "logical_cpus": os.cpu_count(), "python": sys.version,
              "clock": vars(time.get_clock_info("perf_counter"))}
    if hasattr(os, "sched_getaffinity"):
        result["cpu_affinity"] = sorted(os.sched_getaffinity(0))
    return result


def distribution(values):
    median = statistics.median(values)
    return {"count": len(values), "min_ms": min(values), "median_ms": median,
            "max_ms": max(values),
            "median_absolute_deviation_ms": statistics.median(abs(v - median) for v in values)}


def assess(before, after, timing, controls=None):
    if timing.get("reference_controls", False) and controls is None:
        raise ValueError("Required reference controls are missing")
    check = relative_timing_check(before, after, timing["maximum_regression_percent"], timing["jitter_ms"])
    check["candidate_within_limit"] = check["passed"]
    check["distributions"] = {"reference": distribution(before), "candidate": distribution(after)}
    check["reference_control"] = None
    if controls is not None:
        forward = relative_timing_check(before, controls, timing["maximum_regression_percent"], timing["jitter_ms"])
        reverse = relative_timing_check(controls, before, timing["maximum_regression_percent"], timing["jitter_ms"])
        stable = forward["passed"] and reverse["passed"]
        check["reference_control"] = {"passed": stable, "forward": forward, "reverse": reverse}
        check["distributions"]["reference_control"] = distribution(controls)
        if not stable:
            check.update(passed=False, verdict="inconclusive")
            return check
    check["verdict"] = "passed" if check["passed"] else "limit_exceeded"
    return check


def measurement_order(pair, reference, candidate, control=None):
    """Keep the candidate between reference roles and alternate primary-pair order."""
    versions = (reference, candidate, control) if control is not None else (reference, candidate)
    return versions if pair % 2 == 0 else tuple(reversed(versions))


def assess_metric(entry, metric, timing, ceiling_ms=None):
    """Assess an emitted millisecond timer, including every warmup in absolute checks."""
    values = {role: [float(row[metric]) for row in samples] for role, samples in entry["samples"].items()}
    check = assess(values["reference"], values["candidate"], timing, values.get("reference_control"))
    observations = [("sample", role, index + 1, value) for role, rows in values.items()
                    for index, value in enumerate(rows)]
    observations.extend(("warmup", role, index + 1, float(row[metric]))
                        for index, rows in enumerate(entry["warmups"]) for role, row in rows.items())
    if any(not math.isfinite(value) or value <= 0 for _, _, _, value in observations):
        raise ValueError("Expected positive finite internal timer observations")
    if ceiling_ms is not None and (not math.isfinite(ceiling_ms) or ceiling_ms <= 0):
        raise ValueError("The internal timer ceiling must be positive and finite")
    check["metric"] = metric
    check["ceiling_ms"] = ceiling_ms
    check["ceiling_violations"] = [dict(phase=phase, role=role, iteration=index, value_ms=value)
        for phase, role, index, value in observations if ceiling_ms is not None and value > ceiling_ms]
    if check["ceiling_violations"]:
        check["passed"] = False
        if check["verdict"] != "inconclusive":
            check["verdict"] = "ceiling_exceeded"
    return check


def measure_benchmark(name, commands, timing, rules, report, timeout):
    controlled = timing.get("reference_controls", False)
    versions = ("reference", "candidate", "reference_control") if controlled else ("reference", "candidate")
    entry = {"warmups": [], "samples": {v: [] for v in versions},
             "elapsed_ms": {v: [] for v in versions}}
    report.data.setdefault("benchmarks", {})[name] = entry
    for warmup in range(timing["warmups"]):
        results = {version: parse_metrics(report.run(f"warmup-{name}-{warmup + 1}-{version}",
                   commands[version], timeout), rules) for version in ("reference", "candidate")}
        entry["checked_metrics"] = compare_metrics(results["reference"], results["candidate"], rules)
        entry["warmups"].append(results)
    for pair in range(timing["rounds"]):
        order = measurement_order(pair, "reference", "candidate", "reference_control" if controlled else None)
        metrics = {}
        for version in order:
            argv = commands["reference" if version == "reference_control" else version]
            metrics[version] = parse_metrics(report.run(f"metrics-{name}-{pair + 1}-{version}", argv, timeout), rules)
            entry["elapsed_ms"][version].append(report.data["stages"][-1]["elapsed_ms"])
            entry["samples"][version].append(metrics[version])
        entry["checked_metrics"] = compare_metrics(metrics["reference"], metrics["candidate"], rules)
        if controlled:
            # A control must preserve resource counters as well as result values.
            compare_metrics(metrics["reference"], metrics["reference_control"], rules)
            compare_metrics(metrics["reference_control"], metrics["reference"], rules)
    entry["timing"] = assess(entry["elapsed_ms"]["reference"], entry["elapsed_ms"]["candidate"], timing,
                              entry["elapsed_ms"].get("reference_control"))
    report.save()
    return entry
