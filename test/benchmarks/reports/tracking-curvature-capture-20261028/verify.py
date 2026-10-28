"""Verify bounded tracking evidence without rebuilding or running navigation."""
import argparse
import csv
import hashlib
import io
import json
import lzma
import math
from pathlib import Path
import re
import struct
import tarfile
import xml.etree.ElementTree as ET


def sha(data):
    return hashlib.sha256(data).hexdigest()


def bundle(data):
    blobs = {}
    with tarfile.open(fileobj=io.BytesIO(data), mode="r:xz") as stream:
        for member in stream:
            content = stream.extractfile(member).read()
            if member.name == "MANIFEST.json":
                manifest = json.loads(content)
            else:
                expected = member.name.removeprefix("blobs/")
                assert sha(content) == expected
                blobs[expected] = content
    result = {}
    for name, entry in manifest.items():
        value = blobs[entry["sha256"]]
        assert len(value) == entry["bytes"]
        result[name] = value
    return result


def linux_bundle(data):
    with tarfile.open(fileobj=io.BytesIO(data), mode="r:xz") as stream:
        result = {member.name: stream.extractfile(member).read() for member in stream}
    manifest = json.loads(result.pop("manifest.json"))
    assert {name: sha(value) for name, value in result.items()} == manifest
    return result


EXPECTED_TESTS = {
    "rgn.velocity-envelope", "rgn.path-following", "rgn.movement-controller",
    "rgn.controller-frontier", "rgn.controller-lookahead",
    "rgn.controller-lookahead.hermite", "rgn.controller-lookahead.catmull",
    "rgn.controller-lookahead.natural", "rgn.tracking-response", "rgn.editor-route-trace",
}


def check_tests(receipt, xml):
    assert receipt["passed"] and set(receipt["selected_tests"]) == EXPECTED_TESTS
    tests = list(ET.fromstring(xml).iter("testcase"))
    assert {test.attrib["name"] for test in tests} == EXPECTED_TESTS
    outputs = {}
    for test in tests:
        assert test.find("failure") is None and test.find("error") is None
        assert test.find("skipped") is None
        outputs[test.attrib["name"]] = test.findtext("system-out", "")
    assert "curvature_gap_cases=162 terminal_capture_cases=216" in outputs["rgn.tracking-response"]
    assert "curvature_boundary_cases=12" in outputs["rgn.tracking-response"]
    assert "terminal_state_journeys=216" in outputs["rgn.movement-controller"]
    for name in EXPECTED_TESTS:
        if name.startswith("rgn.controller-lookahead"):
            assert "unavoidable_contact_refusals=48 categories=5" in outputs[name]
            assert "physical_lookahead_journeys=96 stop_resume_cycles=192" in outputs[name]
    # CTest truncates passing stdout at 1024 bytes; verify the full matrix from
    # retained per-case reports below instead of inferring its final summary.
    assert "recast-0-0-0 navigation=" in outputs["rgn.editor-route-trace"]


def f32(value):
    return struct.unpack("f", struct.pack("f", value))[0]


def observations(report, trace):
    step = f32(report["time_step_s"])
    previous_v = [0., 0., 0.]
    previous_a = [0., 0., 0.]
    maximum = [0., 0., 0.]
    count = 0
    for row in csv.DictReader(io.StringIO(trace.decode())):
        velocity = [float(row["v" + axis]) for axis in "xyz"]
        acceleration = [float(row["a" + axis]) for axis in "xyz"]
        assert acceleration == [f32(f32(v - p) / step) for v, p in zip(velocity, previous_v)]
        jerk = [f32(f32(a - p) / step) for a, p in zip(acceleration, previous_a)]
        assert all(float(row["command_v" + axis]) == float(row["preferred_v" + axis])
                   == float(row["v" + axis]) for axis in "xyz")
        for index, value in enumerate((velocity, acceleration, jerk)):
            maximum[index] = max(maximum[index], math.hypot(*value))
        previous_v, previous_a = velocity, acceleration
        count += 1
    assert maximum[0] <= 3 and maximum[1] <= 8 and maximum[2] <= 64
    return count


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--check-source", action="store_true")
    args = parser.parse_args()
    folder = Path(__file__).resolve().parent
    qualification = json.loads((folder / "qualification.json").read_text())
    archive = (folder / "evidence.tar.xz").read_bytes()
    assert sha(archive) == qualification["archive_sha256"]
    data = bundle(archive)
    assert len(data) == qualification["logical_files"]
    for name, expected in qualification["source_sha256_lf"].items():
        assert sha(data["owner/source/" + name]) == expected
        if args.check_source:
            assert sha((folder.parents[3] / name).read_bytes().replace(b"\r\n", b"\n")) == expected
    receipt_name = qualification["windows_final_receipt"]
    check_tests(json.loads(data[receipt_name]), data[str(Path(receipt_name).with_name("tests.xml")).replace("\\", "/")])
    linux = linux_bundle(data["owner/linux-evidence.tar.xz"])
    linux_receipts = [name for name in linux if name.endswith("regression.json")]
    assert len(linux_receipts) == 1
    name = linux_receipts[0]
    check_tests(json.loads(linux[name]), linux[str(Path(name).with_name("tests.xml")).replace("\\", "/")])
    assert json.loads(linux["source-sha256.json"]) == qualification["source_sha256_lf"]
    commands = json.loads(linux["commands.json"])
    for name in ("development", "producer-strict", "controller-strict", "regressions-strict",
                 "trace-strict", "producer-cognitive", "regressions-cognitive", "memory"):
        assert commands[name]["exit_code"] == 0
    for name, function, complexity in (("controller", "certifyRoundedStep", "26"),
                                       ("trace", "corpusContracts", "71")):
        errors = re.findall(r"error: function '([^']+)' has cognitive complexity of (\d+)",
                            linux[name + "-cognitive.log"].decode())
        assert errors == [(function, complexity)]
    memory = linux["memory.log"].decode()
    assert "ERROR SUMMARY: 0 errors" in memory and "in use at exit: 0 bytes in 0 blocks" in memory
    assert "10,264 allocs, 10,264 frees" in memory
    for phase in ("curvature", "capture", "numeric"):
        prefix = "owner/qualified-red-" + phase
        receipt = json.loads(data[prefix + ".json"])
        assert receipt["exit_code"] != 0
        reports = [name for name in data if name.startswith(prefix + "/") and name.endswith("regression.json")]
        assert len(reports) == 1 and not json.loads(data[reports[0]])["passed"]
        log_name = str(Path(reports[0]).with_name("tests.log")).replace("\\", "/")
        assert receipt["expected_error"] in data[log_name].decode()
        for path, expected in receipt["source_sha256_lf"].items():
            assert sha(data["owner/final-red-source/qualified-red-" + phase + "/" + path]) == expected
    restoration = json.loads(data["owner/final-library-restoration.json"])
    assert restoration["before_sha256"] == restoration["after_sha256"]
    assert json.loads(data["owner/inherited-cognitive-owner.json"])["body_unchanged"]
    frames = [0, 0]
    outcomes = []
    with (folder / "matrix.csv").open(newline="", encoding="utf-8") as stream:
        matrix = {row["case"]: row for row in csv.DictReader(stream)}
    assert len(matrix) == 32
    for case in sorted(name for name in data if name.startswith("windows-final/") and name.endswith(".json")):
        basename = Path(case).name
        before = json.loads(data["owner/baseline-matrix-output/" + basename])
        after = json.loads(data[case])
        other = json.loads(linux["trace/" + basename])
        row = matrix[basename.removesuffix(".json")]
        assert row["before"] == before["navigation"] and row["after"] == after["navigation"]
        assert int(row["steps_before"]) == before["steps"] and int(row["steps_after"]) == after["steps"]
        assert before["agents"][0]["route"] == after["agents"][0]["route"] == other["agents"][0]["route"]
        assert after["navigation"] == other["navigation"]
        if before["navigation"] == "succeeded":
            assert after["navigation"] == "succeeded"
        assert before["agents"][0]["body_failed"] == after["agents"][0]["body_failed"]
        assert before["agents"][0]["first_failure"] == after["agents"][0]["first_failure"]
        csv_name = basename.removesuffix(".json") + ".csv"
        assert data["windows-final/" + csv_name] == data["owner/final-windows-v1-output/" + csv_name]
        frames[0] += observations(after, data["windows-final/" + csv_name])
        frames[1] += observations(other, linux["trace/" + csv_name])
        outcomes.append((before["navigation"], after["navigation"]))
    assert len(outcomes) == 32
    assert sum(before == "succeeded" for before, _ in outcomes) == 20
    assert sum(after == "succeeded" for _, after in outcomes) == 24
    assert sum(after == "incomplete" for _, after in outcomes) == 4
    assert sum(after == "failed" for _, after in outcomes) == 4
    assert frames == [29220, 29220]
    assert sha((folder / "profile.csv.xz").read_bytes()) == qualification["profile_data_sha256"]
    assert sha((folder / "profile.png").read_bytes()) == qualification["profile_png_sha256"]
    with lzma.open(folder / "profile.csv.xz", "rt", encoding="utf-8", newline="") as stream:
        plotted = list(csv.DictReader(stream))
    for variant, prefix in (("reference", "owner/baseline-matrix-output/"),
                            ("gap_only", "owner/curvature-only-output/"),
                            ("gap_and_capture", "windows-final/")):
        original = list(csv.DictReader(io.StringIO(data[prefix + "recast-1-0-0.csv"].decode())))
        selected = [row for row in plotted if row["variant"] == variant]
        assert len(original) == len(selected)
        distance = 0.
        for observed, rendered in zip(original, selected):
            distance += float(observed["chord"])
            assert float(rendered["distance"]) == distance
            assert all(rendered[key] == observed[key] for key in rendered if key in observed)
    assert qualification["remaining"] == {"checked": 128, "total": 222, "open": 94}
    print("Verified: 10 targeted tests/OS; 20->24 arrivals/32, no loss; 29,220 strict observed frames/OS.")


if __name__ == "__main__":
    main()
