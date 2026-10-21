"""Verify retained handoff contracts, unchanged observations and initial geometry."""

import argparse
from fractions import Fraction
import hashlib
import json
from pathlib import Path
import struct
import xml.etree.ElementTree as ET
import zipfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--current", action="store_true")
    args = parser.parse_args()
    folder = Path(__file__).resolve().parent
    root = folder.parents[3]
    qualification = json.loads((folder / "qualification.json").read_text(encoding="utf-8"))
    digest = lambda data: hashlib.sha256(data).hexdigest()
    archive = folder / "evidence.zip"
    assert digest(archive.read_bytes()) == qualification["archive_sha256"]
    assert digest((folder / "rest-boundary.png").read_bytes()) == qualification["visual_sha256"]
    with zipfile.ZipFile(archive) as evidence:
        assert len(evidence.namelist()) == len(set(evidence.namelist()))
        assert set(evidence.namelist()) == set(qualification["entries"])
        for name, expected in qualification["entries"].items():
            assert digest(evidence.read(name)) == expected, name
        read = lambda name: evidence.read(name).decode("utf-8", errors="replace")
        load = lambda name: json.loads(read(name))
        for name, count in [("windows", 26), ("linux", 22), ("windows-final", 5), ("linux-final", 5)]:
            report = load(name + "/regression.json")
            assert report["passed"] and report["tests"] == count
            assert all(stage["passed"] for stage in report["stages"])
            junit = ET.fromstring(evidence.read(name + "/tests.xml"))
            cases = junit.findall(".//testcase")
            assert len(cases) == len({case.attrib["name"] for case in cases}) == count
            assert {case.attrib["name"] for case in cases} == set(report["selected_tests"])
            assert not junit.findall(".//failure") and not junit.findall(".//error") and not junit.findall(".//skipped")
            if name.endswith("-final"):
                assert "real_braking_handoffs=12" in read(name + "/tests.xml")
                assert "moving_handoff_refusals=2" in read(name + "/tests.xml")
        assert not load("red/regression.json")["passed"]
        assert "Runner owns complete private cohort publication" in read("red/tests.log")
        assert "RGN Java binding test suite passed" in read("windows/java.log")
        assert "BUILD SUCCESSFUL" in read("windows/java.log")
        java = next(stage for stage in load("windows/regression.json")["stages"] if stage["name"] == "java")
        assert java["command"].count("nativeTest") == java["command"].count("verifyPublication") == 1
        review = load("review-initial/qualification.json")
        for stage in review["stages"]:
            if "contracts" not in stage["name"]:
                assert stage["exit"] == 0
        assert load("review-final/qualification.json")["passed"]
        assert "function 'brakingRecoveryHandoff' has cognitive complexity of 31" in read("review-before-extraction/cognitive-contracts.log")
        assert "function 'brakingRecoveryHandoff' has cognitive complexity of 13" in read("review-final/cognitive-contracts.log")
        memory = load("memory/qualification.json")
        assert memory["passed"] and not memory["runner_jolt_memory_qualified"]
        assert "912,459 allocs, 912,459 frees" in read("memory/memcheck.log")
        assert "All heap blocks were freed" in read("memory/memcheck.log")
        assert "ERROR SUMMARY: 0 errors" in read("memory/memcheck.log")

        comparison = load("diagnostic/comparison.json")
        assert comparison["passed"] and comparison["reference_head"] == qualification["base"]
        cpu = set(comparison["excluded_cpu_names"])
        assert cpu == {"build_ms", "build_phases_ms", "calculation_ms", "ground_stages_ns", "last_audit_ms",
                       "last_check_ms", "last_step_ms", "query_ms", "recovery_ms"}

        def facts(value):
            if isinstance(value, dict):
                return {key: facts(item) for key, item in value.items() if key not in cpu}
            if isinstance(value, list):
                return [facts(item) for item in value]
            return value

        def report_facts(value):
            return facts({key: item for key, item in value.items() if key != "cohort_preparation"})

        for row, moving, checks, intersections in zip(comparison["rows"], [15, 41], [75, 72], [31, 65]):
            name = row["case"]
            prefix = "candidate/" + name + "/"
            before, after, final = [load(prefix + file + ".json") for file in ["before-request", "after-request", "final"]]
            assert report_facts(before) == report_facts(after)
            assert report_facts(final) == report_facts(load("reference/" + name + "/final.json"))
            assert evidence.read(prefix + "physical-before.json") == evidence.read(prefix + "physical-after.json")
            bodies = [body for body in load(prefix + "physical-before.json") if body["enabled"]]
            assert len(bodies) == 64 and sum(body["moving"] for body in bodies) == moving
            assert all(body["velocity"] == [0, 0, 0] and body["acceleration"] == [0, 0, 0] for body in bodies)
            receipt = after["cohort_preparation"]
            assert receipt["status"] == 1 and not receipt["published"]
            assert receipt["physical_steps"] == receipt["orders"] == 0
            assert receipt["certificate_checks"] == checks
            margin = receipt["requested_grant"]["tracking_margin"]
            f32 = lambda value: struct.unpack("f", struct.pack("f", value))[0]
            overlaps = []
            for index, a in enumerate(bodies):
                for b in bodies[index + 1:]:
                    distance = sum((Fraction(x) - Fraction(y)) ** 2 for x, y in zip(a["center"], b["center"]))
                    assert distance >= (Fraction(a["radius"]) + Fraction(b["radius"])) ** 2
                    radius = sum(Fraction(f32(body["radius"] + (margin if body["moving"] else 0))) for body in [a, b])
                    if distance < radius ** 2:
                        overlaps.append([a["identity"], b["identity"]])
            assert overlaps == row["expanded_tube_intersections"] and len(overlaps) == intersections
            assert final["steps"] == 3600
    if args.current:
        assert qualification["source_line_endings"] == "LF"
        for name, expected in qualification["source_sha256"].items():
            assert digest((root / name).read_bytes().replace(b"\r\n", b"\n")) == expected, name
    print("Rested handoff: 4 categories verified" + ("; current sources match" if args.current else ""))


if __name__ == "__main__":
    main()
