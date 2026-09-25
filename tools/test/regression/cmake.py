"""CMake/CTest adapter; project requirements come exclusively from the policy."""

from pathlib import Path
import re

from .core import text_sha


def read_cache(build):
    """Read the configured build without selecting or changing its configuration."""
    result = {}
    for line in (build / "CMakeCache.txt").read_text(encoding="utf-8").splitlines():
        if re.match(r"^[^#/][^:]*:[^=]+=", line):
            key, value = line.split("=", 1)
            result[key.split(":", 1)[0]] = value
    return result


def cache(build, policy):
    result = read_cache(build)
    configuration = policy["configuration"]
    if result.get("CMAKE_CONFIGURATION_TYPES"):
        if configuration not in result["CMAKE_CONFIGURATION_TYPES"].split(";"):
            raise ValueError(f"Missing build configuration {configuration}: {build}")
    elif result.get("CMAKE_BUILD_TYPE") != configuration:
        raise ValueError(f"Expected {configuration} build: {build}")
    booleans = {"ON": {"ON", "TRUE", "1", "YES"}, "OFF": {"OFF", "FALSE", "0", "NO", ""}}
    for name, expected in policy["required_cache"].items():
        actual = result.get(name)
        if actual is None or (actual.upper() not in booleans[expected] if expected in booleans else actual != expected):
            raise ValueError(f"Required configuration {name}={expected} missing: {build}")
    return result


def manifest(build, policy):
    result = {}
    path = build / policy["manifest"].format(configuration=policy["configuration"])
    for line in path.read_text(encoding="utf-8").splitlines():
        name, executable = line.split("|", 1)
        if not re.fullmatch(r"[A-Za-z0-9_.-]+", name) or name in result or not Path(executable).is_file():
            raise ValueError(f"Invalid, duplicate or missing benchmark executable: {name}")
        result[name] = [executable]
    if not result:
        raise ValueError("Empty benchmark manifest")
    for name, entry in policy["additional_benchmarks"].items():
        if name in result or entry["from"] not in result:
            raise ValueError(f"Duplicate benchmark or missing variant source: {name}")
        result[name] = [*result[entry["from"]], *entry["arguments"]]
    return result


def protected_files(sources, patterns):
    inventories = {}
    for version, source in sources.items():
        files = {path.relative_to(source).as_posix(): text_sha(path)
                 for pattern in patterns for path in source.glob(pattern) if path.is_file()}
        if not files:
            raise ValueError(f"Empty protected file inventory: {patterns}, {source}")
        inventories[version] = files
    before, after = inventories["reference"], inventories["candidate"]
    for name, digest in before.items():
        if after.get(name) != digest:
            raise ValueError(f"Protected baseline/workload changed; review required: {name}")
    return {"sha256": before, "added": sorted(after.keys() - before.keys())}
