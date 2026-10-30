"""Strict, versioned JSON policies. Objects merge; lists replace on inheritance."""

import hashlib
import json
import math
from pathlib import Path
import re
from string import Formatter


class _Placeholder(dict):
    def __missing__(self, key):
        return _Placeholder() if key.endswith("_benchmarks") else "value"


def _object(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f"Duplicate policy key: {key}")
        result[key] = value
    return result


def _merge(base, change):
    result = dict(base)
    for key, value in change.items():
        result[key] = _merge(result[key], value) if isinstance(value, dict) and isinstance(result.get(key), dict) else value
    return result


def _read(path, stack):
    path = path.resolve()
    if path in stack:
        raise ValueError(f"Policy inheritance cycle: {path}")
    data = json.loads(path.read_text(encoding="utf-8"), object_pairs_hook=_object)
    if not isinstance(data, dict):
        raise ValueError("Policy must be an object")
    parent = data.pop("extends", None)
    if parent is not None:
        if not isinstance(parent, str) or not parent or Path(parent).is_absolute():
            raise ValueError("extends must name a relative policy file")
        data = _merge(_read(path.parent / parent, (*stack, path)), data)
    return data


def _keys(value, keys, location):
    if not isinstance(value, dict) or set(value) != set(keys.split()):
        raise ValueError(f"Expected exactly these keys at {location}: {keys}")


def _strings(value, location, empty=False):
    if not isinstance(value, list) or (not value and not empty) or any(
            not isinstance(item, str) or not item for item in value):
        raise ValueError(f"Expected a list of nonempty strings: {location}")


def _number(value, location, minimum=0, integer=False):
    if type(value) not in (int, float) or not math.isfinite(value) or value < minimum or (integer and type(value) is not int):
        raise ValueError(f"Invalid numeric policy: {location}")


def _relative(value, location):
    if not isinstance(value, str) or not value or Path(value).is_absolute() or ".." in Path(value).parts or "\\" in value or ":" in value:
        raise ValueError(f"Expected a relative POSIX path: {location}")


def command(template, context):
    allowed = {"python", "tools", "reference_source", "candidate_source", "reference_engine_source", "candidate_engine_source", "reference_build",
               "candidate_build", "output", "compiler", "configuration", "rounds", "maximum_regression_percent", "jitter_ms", "warmups"}
    for token in template:
        for _, field, spec, conversion in Formatter().parse(token):
            if field is not None and (spec or conversion or (field not in allowed and not re.fullmatch(
                    r"(reference|candidate)_benchmarks\[[A-Za-z0-9_.-]+\]", field))):
                raise ValueError(f"Unknown or unsupported command placeholder: {field}")
    return [token.format_map(context) for token in template]


def load_policy(path):
    data = _read(Path(path), ())
    _keys(data, "version name systems build tests protected_files metrics timing timeouts checks", "root")
    if type(data["version"]) is not int or data["version"] != 1:
        raise ValueError("Unsupported policy version")
    if not isinstance(data["name"], str) or not re.fullmatch(r"[A-Za-z0-9_-]+", data["name"]):
        raise ValueError("Invalid policy name")
    _strings(data["systems"], "systems")
    build = data["build"]
    _keys(build, "configuration required_cache equal_cache manifest additional_benchmarks", "build")
    if not isinstance(build["configuration"], str) or not re.fullmatch(r"[A-Za-z0-9_-]+", build["configuration"]):
        raise ValueError("Invalid CMake configuration")
    if not isinstance(build["required_cache"], dict) or not build["required_cache"] or any(
            not isinstance(v, str) or not v for v in build["required_cache"].values()):
        raise ValueError("required_cache must contain string values")
    _strings(build["equal_cache"], "equal_cache")
    try:
        build["equal_cache"] = [key.format(configuration=build["configuration"].upper())
                                for key in build["equal_cache"]]
    except (KeyError, ValueError, AttributeError) as error:
        raise ValueError("Invalid configuration placeholder in equal_cache") from error
    _relative(build["manifest"], "manifest")
    build["manifest"].format(configuration=build["configuration"])
    if not isinstance(build["additional_benchmarks"], dict):
        raise ValueError("additional_benchmarks must be an object")
    for name, entry in build["additional_benchmarks"].items():
        if not re.fullmatch(r"[A-Za-z0-9_.-]+", name):
            raise ValueError("Invalid benchmark name")
        _keys(entry, "from arguments", name)
        if not isinstance(entry["from"], str) or not entry["from"]:
            raise ValueError("Missing benchmark source")
        _strings(entry["arguments"], name)
    _keys(data["tests"], "benchmark_pattern required_patterns", "tests")
    _strings(data["tests"]["required_patterns"], "required_patterns")
    for pattern in [data["tests"]["benchmark_pattern"], *data["tests"]["required_patterns"]]:
        if not isinstance(pattern, str) or not pattern:
            raise ValueError("Empty test pattern")
        re.compile(pattern)
    _keys(data["protected_files"], "baselines workloads", "protected_files")
    for name, patterns in data["protected_files"].items():
        _strings(patterns, name)
        for pattern in patterns:
            _relative(pattern, name)
    _keys(data["metrics"], "timing_pattern resource_pattern", "metrics")
    for pattern in data["metrics"].values():
        if not isinstance(pattern, str) or not pattern:
            raise ValueError("Empty metric pattern")
        re.compile(pattern)
    timing_keys = "rounds warmups maximum_regression_percent jitter_ms"
    if isinstance(data["timing"], dict) and "reference_controls" in data["timing"]:
        timing_keys += " reference_controls"
        if type(data["timing"]["reference_controls"]) is not bool:
            raise ValueError("reference_controls must be a boolean")
    _keys(data["timing"], timing_keys, "timing")
    for key, value in data["timing"].items():
        if key == "reference_controls":
            continue
        _number(value, key, 2 if key == "rounds" else 1 if key == "warmups" else 0,
                key in ("rounds", "warmups"))
    _keys(data["timeouts"], "build tests benchmark check", "timeouts")
    for key, value in data["timeouts"].items():
        _number(value, key, 1)
    if not isinstance(data["checks"], dict):
        raise ValueError("checks must be an object")
    for name, check in data["checks"].items():
        _keys(check, "command result_file success_path", "check")
        if not isinstance(name, str) or not re.fullmatch(r"[A-Za-z0-9_-]+", name):
            raise ValueError("Invalid check id")
        _strings(check["command"], name)
        # Validate placeholders without requiring benchmark discovery at load time.
        command(check["command"], _Placeholder())
        _relative(check["result_file"], name)
        _strings(check["success_path"], name)
    return data


def policy_digest(data):
    return hashlib.sha256(json.dumps(data, sort_keys=True, separators=(",", ":"), allow_nan=False).encode()).hexdigest()
