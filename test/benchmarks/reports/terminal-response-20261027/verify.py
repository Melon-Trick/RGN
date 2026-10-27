"""Verify retained component evidence without building or running navigation."""
import argparse
import csv
import hashlib
import io
import json
from pathlib import Path
import re
import struct
import xml.etree.ElementTree as ET
import zipfile


def digest(data):
    return hashlib.sha256(data).hexdigest()


def verify(check_source=False):
    report = Path(__file__).resolve().parent
    root = report.parents[3]
    qualification = json.loads((report / "qualification.json").read_text())
    assert digest((report / "evidence.zip").read_bytes()) == qualification["archive_sha256"]
    with zipfile.ZipFile(report / "evidence.zip") as archive:
        manifest = json.loads(archive.read("MANIFEST.json"))
        assert set(archive.namelist()) == set(manifest) | {"MANIFEST.json"}
        for name, entry in manifest.items():
            data = archive.read(name)
            assert len(data) == entry["bytes"] and digest(data) == entry["sha256"], name
        for entry in json.loads(archive.read("closed-archive-index.json")).values():
            assert digest(archive.read(entry["retained_name"])) == entry["sha256"]

        def raw(name):
            return archive.read("scratch/" + name)

        def obj(name):
            return json.loads(raw(name))

        def one(folder, leaf):
            matches = [name for name in manifest if name.startswith("scratch/" + folder + "/")
                       and name.endswith("/" + leaf)]
            assert len(matches) == 1, matches
            return archive.read(matches[0])

        expected = {"rgn.velocity-envelope", "rgn.path-following", "rgn.movement-controller",
                    "rgn.controller-frontier", "rgn.controller-lookahead",
                    "rgn.controller-lookahead.catmull", "rgn.controller-lookahead.hermite",
                    "rgn.controller-lookahead.natural", "rgn.reservation-execution", "rgn.driven-motion"}
        policies = {digest(archive.read(name)) for name in manifest
                    if name.startswith("scratch/policy-snapshots/")}
        for folder in ("pipeline-windows", "linux-pipeline/development"):
            record = json.loads(one(folder, "regression.json"))
            tests = ET.fromstring(one(folder, "tests.xml"))
            assert record["passed"] and record["tests"] == 10
            assert set(record["selected_tests"]) == expected
            assert record["policy_sha256"] in policies
            assert int(tests.attrib["tests"]) == 10 and int(tests.attrib["failures"]) == 0
            assert not tests.findall(".//failure") and not tests.findall(".//error")
            text = ET.tostring(tests).decode()
            assert "terminal_state_journeys=216" in text
            assert "terminal_gramian_comparisons=180" in text

        final = obj("linux-pipeline/result.json")
        assert all(run["exit_code"] == 0 for run in final["runs"])
        assert len([run for run in final["runs"] if run["name"].endswith("-strict")]) == 6
        memory = raw("linux-pipeline/memory.stderr").decode()
        assert "0 bytes in 0 blocks" in memory and "ERROR SUMMARY: 0 errors" in memory
        assert "memory_terminal_journeys=12" in raw("linux-pipeline/memory.stdout").decode()
        assert "PROGRAM TOTALS" in raw("linux-pipeline/annotate.stdout").decode()
        objects = obj("linux-pipeline/object-comparison.json")
        assert objects["count_before"] == objects["count_after"] == 428
        assert not objects["added"] and not objects["removed"]
        assert set(objects["changed"]) == {"movement_controller.cpp.o#0",
                "navigation_path_follower.cpp.o#0", "trajectory_tracking.cpp.o#0"}

        old = list(csv.DictReader(io.StringIO(raw("original-linux-matrix.csv").decode())))
        assert len(old) == 18
        assert all(int(row["arrived"]) == 0 and int(row["steps"]) == 2048 for row in old)
        for label in ("windows", "linux"):
            prefix = "pipeline-" + label + "-post/"
            assert all(run["exit_code"] == 0 for run in obj(prefix + "result.json")["runs"])
            new = list(csv.DictReader(io.StringIO(raw(prefix + "matrix.stdout").decode())))
            assert len(new) == 18
            assert all(int(row["arrived"]) == 1 and int(row["steps"]) <= 2048 for row in new)
            for row in new:
                assert float(row["max_speed"]) <= 8 and float(row["max_acceleration"]) <= 16
                assert float(row["max_jerk"]) <= 32 and float(row["final_distance"]) <= .2
            assert set(int(row["steps"]) for row in new) == {66, 137, 275}

        for label in ("windows", "linux"):
            record = obj("pipeline-" + label + "/result.json")
            assert all(run["exit_code"] == 0 for run in record["runs"])
            with zipfile.ZipFile(io.BytesIO(raw("pipeline-" + label + "/commands.zip"))) as z:
                after = z.read("commands.bin")
            with zipfile.ZipFile(io.BytesIO(raw("audited-" + label + "/commands.zip"))) as z:
                before = z.read("commands.bin")
            assert after == before and len(after) == 1412688
            assert digest(after) == record["command_sha256"]
            assert struct.unpack("<II", after[:8]) == (368, 760)
            journeys = raw("pipeline-" + label + "/journeys.log").decode()
            frames = re.findall(r"frames=(\d+) terminal=(\d+)", journeys)
            assert len(frames) == 64 and all(reason == "1" for _, reason in frames)
            assert sum(int(count) for count, _ in frames) == 12566
            if label == "linux":
                assert after[-512 * 104:] == raw("original-public-linux.bin")
            recast = obj("recast-" + label + "/result.json")
            assert all(run["exit_code"] == 0 for run in recast["runs"])
            assert len(recast["journeys"]) == 8
            for row in recast["journeys"]:
                assert row["state"] == 5
                assert row["executions"] == row["acknowledged"] == row["planned_actions"]
                assert row["steps"] in {844, 850, 5098}

        cognitive = {run["label"]: run["findings"] for run in obj("cognitive/result.json")["runs"]}
        assert cognitive["movement_controller"] == [["certifyRoundedStep", "26"]]
        assert cognitive["navigation_path_follower"] == [["prepareTracking", "113"]]
        assert cognitive["controller_recovery_tests"] == []
        assert cognitive["velocity_envelope_tests"] == []
        assert cognitive["trajectory_tracking"] == []
        assert cognitive["path_following_tests"] == [["semanticBoundaryRefusals", "59"]]

        benchmark = obj("benchmark/regression.json")
        assert benchmark["passed"]
        assert set(benchmark["binary_controls"]) == {"path-following", "navigation-engine", "avoidance"}
        for name, control in benchmark["binary_controls"].items():
            if control["identical"]:
                assert not control["remeasured"]
            else:
                assert control["remeasured"] and benchmark["benchmarks"][name]["timing"]["passed"]
                timing = benchmark["benchmarks"][name]["timing"]
                assert timing["reference_control"]["passed"]
                assert all(distribution["count"] == 8 for distribution in timing["distributions"].values())
        for control in benchmark["object_controls"].values():
            assert control["reference_sha256"] == control["candidate_sha256"]

        for name, expected_digest in qualification["source_sha256"].items():
            assert digest(archive.read("after/" + name).replace(b"\r\n", b"\n")) == expected_digest
            if check_source:
                assert digest((root / name).read_bytes().replace(b"\r\n", b"\n")) == expected_digest
    print("terminal-response: five retained categories verified; component scope only")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check-source", action="store_true")
    verify(parser.parse_args().check_source)
