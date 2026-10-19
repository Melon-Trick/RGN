"""Verify native bytes, lossless CPU-only deltas, executed contracts and profiles."""
from pathlib import Path, PurePosixPath
import hashlib
import json
import re
import sys
import tarfile
import xml.etree.ElementTree as ET


def digest(data):
    return hashlib.sha256(data).hexdigest()


def cpu_path(path):
    return (len(path) == 1 and path[0] in {
        "build_ms", "build_phases_ms", "ground_stages_ns", "last_audit_ms", "last_step_ms"}
        or len(path) == 3 and path[0] == "agents" and isinstance(path[1], int)
        and path[2] == "query_ms"
        or path in {("reservations", "recovery_ms"), ("formation", "calculation_ms")})


def cpu_spans(text):
    """Locate only whitelisted CPU values, retaining the native spelling of every byte.

    O(n) input scanning and at most O(n) decoder scratch for n report characters;
    only the root, agent records and two metadata objects need recursive descent.
    No navigation simulation, tolerance, resource exclusion or command execution.
    """
    decoder = json.JSONDecoder()
    spans = {}

    def whitespace(index):
        while index < len(text) and text[index].isspace():
            index += 1
        return index

    def walk(index, path):
        index = whitespace(index)
        if cpu_path(path):
            _, end = decoder.raw_decode(text, index)
            assert path not in spans
            spans[path] = (index, end)
            return end
        descend = (not path or path in {("agents",), ("reservations",), ("formation",)}
                   or len(path) == 2 and path[0] == "agents" and isinstance(path[1], int))
        if not descend:
            return decoder.raw_decode(text, index)[1]
        if text[index] == "{":
            index = whitespace(index + 1)
            while text[index] != "}":
                key, index = decoder.raw_decode(text, index)
                assert isinstance(key, str)
                index = whitespace(index)
                assert text[index] == ":"
                index = whitespace(walk(index + 1, path + (key,)))
                if text[index] != ",":
                    break
                index = whitespace(index + 1)
            assert text[index] == "}"
            return index + 1
        assert text[index] == "["
        index, item = whitespace(index + 1), 0
        while text[index] != "]":
            index = whitespace(walk(index, path + (item,)))
            item += 1
            if text[index] != ",":
                break
            index = whitespace(index + 1)
        assert text[index] == "]"
        return index + 1

    assert whitespace(walk(0, ())) == len(text)
    return spans


def cpu_values(payload):
    text = payload.decode("utf-8")
    return [{"path": list(path), "json": text[start:end]}
            for path, (start, end) in cpu_spans(text).items()]


def restore_cpu_values(reference, values):
    text = reference.decode("utf-8")
    spans = cpu_spans(text)
    replacements = {}
    for record in values:
        path, value = tuple(record["path"]), record["json"]
        assert cpu_path(path) and path in spans and path not in replacements
        _, end = json.JSONDecoder().raw_decode(value)
        assert end == len(value)
        replacements[path] = value
    assert replacements.keys() == spans.keys()
    output, previous = [], 0
    for path, (start, end) in sorted(spans.items(), key=lambda item: item[1][0]):
        output.extend((text[previous:start], replacements[path]))
        previous = end
    output.append(text[previous:])
    return "".join(output).encode("utf-8")


def archive_members(root, record):
    data = (root / record["file"]).read_bytes()
    assert len(data) == record["bytes"] and digest(data) == record["sha256"]
    result = {}
    with tarfile.open(root / record["file"], "r|gz") as archive:
        for member in archive:
            path = PurePosixPath(member.name)
            assert member.isfile() and not path.is_absolute() and ".." not in path.parts
            assert member.name in record["members"] and member.name not in result
            payload = archive.extractfile(member).read()
            info = record["members"][member.name]
            assert len(payload) == info["bytes"] and digest(payload) == info["sha256"]
            result[member.name] = payload
    assert result.keys() == record["members"].keys()
    return result


def terminal_witnesses(data):
    """Enclose the seven refused next steps, then compare sphere overlap exactly."""
    from fractions import Fraction
    import math
    import numpy as np

    def adjacent(value, direction):
        return float(np.nextafter(np.float32(value), np.float32(direction)))

    def down(value):
        return adjacent(value, -math.inf)

    def up(value):
        return adjacent(value, math.inf)

    def multiply(a, b):
        value = a * b
        assert Fraction(value) == Fraction(a) * Fraction(b)
        return value

    def add(a, b):
        value = a + b
        assert Fraction(value) == Fraction(a) + Fraction(b)
        return value

    def inverse(lower, upper, origin, dt):
        return (add(origin, down(multiply(down(lower), dt))),
                add(origin, up(multiply(up(upper), dt))))

    witnessed = 0
    for case in ("forward", "reverse", "mixed", "retired"):
        scene = json.loads(data[f"inputs/{case}/scene.json"])
        capture = json.loads(data[f"inputs/{case}/capture.json"])
        dt = float(np.float32(json.loads(data[f"inputs/{case}/clock.json"])["time_step_s"]))
        for row in json.loads(data[f"native/reference/{case}.json"])["results"]:
            if row["schedule_status"] == 0:
                continue
            state, actor = row["states"][-1], capture["actors"][row["actor"]]
            jerk = scene["actors"][row["actor"]]["profile"]["maximumJerk"]
            box = []
            for axis in range(3):
                lower, upper = inverse(-jerk, jerk, state["acceleration"][axis], dt)
                lower, upper = inverse(lower, upper, state["velocity"][axis], dt)
                position, offset, step = (np.float32(state["position"][axis]),
                                          np.float32(actor["center_offset"][axis]), np.float32(dt))
                box.append((float(np.float32(position + np.float32(np.float32(down(lower)) * step) + offset)),
                            float(np.float32(position + np.float32(np.float32(up(upper)) * step) + offset))))
            found = False
            for other in capture["actors"]:
                if not other["enabled"] or not (other["parked"] or other["arrived"]):
                    continue
                center = [float(np.float32(np.float32(p) + np.float32(o)))
                          for p, o in zip(other["position"], other["center_offset"])]
                farthest = sum(max(abs(Fraction(lo) - Fraction(c)),
                                   abs(Fraction(hi) - Fraction(c))) ** 2
                               for (lo, hi), c in zip(box, center))
                radius = Fraction(actor["radius"]) + Fraction(other["radius"])
                found |= farthest < radius * radius
            assert found, (case, row["actor"])
            witnessed += 1
    assert witnessed == 7
    return witnessed


def verify(root):
    q = json.loads((root / "qualification.json").read_text(encoding="utf-8"))
    data = archive_members(root, q["archive"])
    load = lambda name: json.loads(data[name])
    reports = {row["reference_member"]: load(row["delta"]) for row in q["replays"]}
    assert len(reports) == 149
    parent = root / q["parent"]["file"]
    assert digest(parent.read_bytes()) == q["parent"]["sha256"]
    comparisons = 0
    with tarfile.open(parent, "r|gz") as archive:
        for member in archive:
            if member.name not in reports:
                continue
            assert member.isfile()
            before, patch = archive.extractfile(member).read(), reports[member.name]
            assert digest(before) == patch["reference_sha256"]
            after = restore_cpu_values(before, patch["values"])
            assert len(after) == patch["candidate_bytes"]
            assert digest(after) == patch["candidate_sha256"]
            comparisons += 1
    assert comparisons == 149
    complete, actors = 0, 0
    for case in ("forward", "reverse", "mixed", "retired"):
        before, after = data[f"native/reference/{case}.json"], data[f"native/candidate/{case}.json"]
        assert before == after
        rows = json.loads(after)["results"]
        assert all(row["route_status"] == 0 for row in rows)
        actors += len(rows)
        complete += sum(row["schedule_status"] == 0 for row in rows)
    assert actors == 50 and complete == 43
    assert terminal_witnesses(data) == 7
    for platform in ("windows", "linux"):
        record = load(f"development/{platform}/regression.json")
        assert record["passed"] and record["tests"] == 94 and record["publication"]
        tests = ET.fromstring(data[f"development/{platform}/tests.xml"]).findall(".//testcase")
        assert len(tests) == 94 and not any(test.find(tag) is not None
                                          for test in tests for tag in ("failure", "error", "skipped"))
        assert all(stage["passed"] and stage["exit_code"] == 0 for stage in record["stages"])
        java = next(stage for stage in record["stages"] if stage["name"] == "java")
        assert all(task in java["command"] for task in ("check", "nativeTest", "build", "verifyPublication"))
        assert b"BUILD SUCCESSFUL" in data[f"development/{platform}/java.log"]
        identity = load(f"archive-identity-{platform}.json")
        a, b = identity["rows"]
        assert a["members"].keys() == b["members"].keys()
        changed = [name for name in a["members"] if a["members"][name] != b["members"][name]]
        assert changed == ["movement_controller.cpp." + ("obj" if platform == "windows" else "o")]
    clang = load("clang/qualification.json")
    assert len(clang["rows"]) == 2 and all(row["exit"] == 0 for row in clang["rows"])
    diagnostics = []
    for role in ("reference", "candidate"):
        diagnostics.append(re.findall(r"error: (.*?) \[", data[f"strict/{role}.log"].decode()))
    assert len(diagnostics[0]) == 3 and diagnostics[0] == diagnostics[1]
    counts = {}
    for role in ("reference", "candidate"):
        profile = data[f"callgrind/{role}.callgrind"].decode()
        count = int(re.search(r"^totals: (\d+)", profile, re.M)[1])
        assert count == int(re.search(r"Collected\s*:\s*(\d+)", data[f"callgrind/{role}.valgrind.log"].decode())[1])
        counts[role] = count
    assert data["callgrind/reference.native.log"] == data["callgrind/candidate.native.log"]
    assert counts == {"reference": 110170508, "candidate": 105626154}
    reduction = 100 * (1 - counts["candidate"] / counts["reference"])
    # Recompute paired checks with the repository's pinned, shared measurement rules.
    repository = root.parents[3]
    for name, expected in q["measurement_sources"].items():
        assert digest((repository / name).read_bytes().replace(b"\r\n", b"\n")) == expected
    sys.path.insert(0, str(repository / "tools/test"))
    from regression.core import compare_metrics, parse_metrics
    from regression.timing import assess
    measurements = load("benchmarks/regression.json")
    assert measurements["passed"]
    rules, timing = q["metric_rules"], measurements["policy"]
    assert timing == {"rounds": 8, "warmups": 1, "maximum_regression_percent": 10,
                      "jitter_ms": 5, "reference_controls": True}
    for name, entry in measurements["benchmarks"].items():
        assert all(len(samples) == 8 for samples in entry["samples"].values())
        check = assess(entry["elapsed_ms"]["reference"], entry["elapsed_ms"]["candidate"],
                       timing, entry["elapsed_ms"]["reference_control"])
        assert check["passed"] and check["verdict"] == "passed"
        for index in range(8):
            parsed = {}
            for role in ("reference", "candidate", "reference_control"):
                parsed[role] = parse_metrics(data[f"benchmarks/metrics-{name}-{index+1}-{role}.log"].decode(), rules)
                assert parsed[role] == entry["samples"][role][index]
            compare_metrics(parsed["reference"], parsed["candidate"], rules)
            compare_metrics(parsed["reference"], parsed["reference_control"], rules)
    assert len(measurements["benchmarks"]) == 2
    binaries = load("benchmarks/identity.json")["rows"]
    assert len(binaries) == 21 and sum(row["identical"] for row in binaries) == 19
    selection = load("benchmarks/selection-audit.json")
    assert selection["passed"] and len(selection["rows"]) == 21
    assert all(row["selected"] == row["controller_object_linked"] for row in selection["rows"])
    assert sum(row["selected"] for row in selection["rows"]) == 2
    assert not q["ground_closure_allowed"]
    print(f"Verified {len(data)} members, {comparisons} reconstructed native reports, "
          f"50 byte-identical schedules; instruction reduction {reduction:.6f}%.")


if __name__ == "__main__":
    verify(Path(__file__).resolve().parent)
