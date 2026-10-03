"""Domain-independent results, measurements and process reporting."""

import hashlib
import json
import math
from decimal import Decimal, InvalidOperation
from pathlib import Path
import re
import statistics
import subprocess
import time
import xml.etree.ElementTree as ET


class Report:
    """One fail-closed report and separate process logs for a campaign."""

    def __init__(self, output, **metadata):
        self.output = Path(output).resolve()
        self.output.mkdir(parents=True, exist_ok=True)
        self.path = self.output / "regression.json"
        self.data = {"passed": False, "stages": [], **metadata}
        self.save()

    def save(self):
        temporary = self.path.with_suffix(".tmp")
        temporary.write_text(json.dumps(self.data, indent=2, allow_nan=False) + "\n", encoding="utf-8")
        # Windows readers can temporarily deny deletion/rename while reading the previous report.
        # Keep that complete version intact; retry only this atomic replacement, never a benchmark.
        for attempt in range(8):
            try:
                temporary.replace(self.path)
                break
            except PermissionError as error:
                if getattr(error, "winerror", None) not in (5, 32, 33) or attempt == 7:
                    raise
                time.sleep(0.01 * (2 ** attempt))

    def run(self, name, command, timeout):
        if not re.fullmatch(r"[A-Za-z0-9_.-]+", name) or any(s["name"] == name for s in self.data["stages"]):
            raise ValueError(f"Invalid or repeated stage name: {name}")
        print(name, flush=True)
        stage = {"name": name, "command": list(map(str, command)), "passed": False}
        self.data["stages"].append(stage)
        self.save()
        log = self.output / f"{name}.log"
        started = time.perf_counter()
        try:
            # Pipe EOF avoids the backoff polling of wait(timeout) on a file sink.
            result = subprocess.run(stage["command"], stdout=subprocess.PIPE,
                                    stderr=subprocess.STDOUT, timeout=timeout)
        except subprocess.TimeoutExpired as error:
            log.write_bytes(error.output or b"")
            stage["timed_out"] = True
            raise
        stage["elapsed_ms"] = (time.perf_counter() - started) * 1000
        log.write_bytes(result.stdout)
        stage["exit_code"] = result.returncode
        if result.returncode:
            raise RuntimeError(f"{name} failed ({result.returncode}); see {log}")
        stage["passed"] = True
        self.save()
        return log.read_text(encoding="utf-8", errors="replace")


def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def relative_timing_check(before, after, maximum_regression_percent, jitter_ms=0):
    if not math.isfinite(maximum_regression_percent) or maximum_regression_percent < 0:
        raise ValueError("The allowed median regression must be finite and nonnegative")
    if not math.isfinite(jitter_ms) or jitter_ms < 0:
        raise ValueError("The timing jitter allowance must be finite and nonnegative")
    if (len(before) != len(after) or len(before) < 2
            or any(not math.isfinite(value) or value <= 0 for value in before + after)):
        raise ValueError("Expected equal nonempty pairs of positive finite query times")
    reference = statistics.median(before)
    candidate = statistics.median(after)
    allowed = max(reference * (1 + maximum_regression_percent / 100), reference + jitter_ms)
    return {"passed": candidate <= allowed, "reference_median_ms": reference,
            "candidate_median_ms": candidate, "maximum_allowed_median_ms": allowed,
            "maximum_median_regression_percent": maximum_regression_percent,
            "jitter_allowance_ms": jitter_ms}


def text_sha(path):
    # Git may check out CRLF on Windows and LF on Linux; compare the same source text.
    return hashlib.sha256(path.read_text(encoding="utf-8").encode("utf-8")).hexdigest()


def check_catalogs(reference, candidate, required_patterns):
    names = []
    for catalog in (reference, candidate):
        tests = catalog["tests"]
        current = {test["name"] for test in tests}
        if len(current) != len(tests) or not current:
            raise ValueError("Empty or duplicate CTest catalog")
        for pattern in required_patterns:
            if not any(re.search(pattern, name) for name in current):
                raise ValueError(f"Required test family missing: {pattern}")
        for test in tests:
            if any(prop["name"] == "DISABLED" and prop["value"]
                   for prop in test.get("properties", [])):
                raise ValueError(f"Disabled test: {test['name']}")
        names.append(current)
    removed = names[0] - names[1]
    if removed:
        raise ValueError(f"Removed tests require review: {sorted(removed)}")
    return {"reference": len(names[0]), "candidate": len(names[1]),
            "added": sorted(names[1] - names[0]), "removed": []}


def check_junit(path, expected=None):
    cases = ET.parse(path).getroot().findall(".//testcase")
    if not cases or any(case.find(tag) is not None
                        for case in cases for tag in ("failure", "error", "skipped")):
        raise ValueError(f"Failed, skipped or empty test run: {path}")
    names = [case.get("name") for case in cases]
    if len(set(names)) != len(names) or (expected is not None and set(names) != set(expected)):
        raise ValueError(f"Executed tests differ from the CTest catalog: {path}")
    return len(cases)


def parse_metrics(text, rules):
    result = {}
    for line in text.splitlines():
        key, separator, value = line.partition("=")
        if not separator or not re.fullmatch(r"[A-Za-z_][A-Za-z_0-9]*", key) or not value:
            raise ValueError(f"Invalid benchmark output: {line}")
        if key in result:
            raise ValueError(f"Duplicate benchmark metric: {key}")
        # Reject NaN/inf even in telemetry that the historical baseline only records.
        try:
            number = float(value.removesuffix("x"))
        except ValueError:
            raise ValueError(f"Non-numeric benchmark metric: {line}") from None
        if not math.isfinite(number):
            raise ValueError(f"Nonfinite benchmark metric: {line}")
        if re.search(rules["timing_pattern"], key) and number < 0:
            raise ValueError(f"Negative timing metric: {line}")
        result[key] = value
    if not result:
        raise ValueError("Empty benchmark output")
    return result


def compare_metrics(before, after, rules):
    if before.keys() != after.keys():
        raise ValueError("Benchmark metric schema changed")
    checked = 0
    for key, value in before.items():
        if re.search(rules["timing_pattern"], key):
            continue
        checked += 1
        if re.search(rules["resource_pattern"], key):
            # Preserve exact decimal resource limits, including one-unit regressions
            # above binary floating-point precision. Functional values retain raw text.
            try:
                reference, candidate = Decimal(value), Decimal(after[key])
                accepted = (reference.is_finite() and candidate.is_finite()
                            and 0 <= candidate <= reference)
            except InvalidOperation:
                accepted = False
            if not accepted:
                raise ValueError(f"Resource regression: {key} {value} -> {after[key]}")
        elif after[key] != value:
            raise ValueError(f"Functional metric changed: {key} {value} -> {after[key]}")
    return checked
