"""Verify retained terminal-recovery contracts and scoped regressions; no global qualification."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import xml.etree.ElementTree as ET
import zipfile


def sha(data):
    return hashlib.sha256(data).hexdigest()


def verify(check_source):
    root = Path(__file__).resolve().parent
    q = json.loads((root / "qualification.json").read_text())
    assert sha((root / "evidence.zip").read_bytes()) == q["archive_sha256"]
    for name, digest in q["visual_sha256"].items():
        data = (root / name).read_bytes()
        assert sha(data.replace(b"\r\n", b"\n") if name.endswith(".csv") else data) == digest
    expected = {"rgn.ground-jump-journey", "rgn.ground-jump-publication", "rgn.ground-jump-owned-publication",
                "rgn.ground-jump-terminal-notifications", "rgn.ground-jump-owned-terminal-notifications",
                "rgn.navigation-engine", "rgn.engine-async-publication", "rgn.engine-action-execution",
                "rgn.engine-driven-interruption"}
    terminal_names = {"rgn.ground-jump-terminal-notifications", "rgn.ground-jump-owned-terminal-notifications"}
    red = "terminal_unknown=0/48 unsupported=0/48 wrong_floor=0/48 cancelled=48/48 failed=0/48"
    green = "terminal_unknown=48/48 unsupported=48/48 wrong_floor=48/48 cancelled=48/48 failed=48/48"
    publication = "publication_rejected_arrivals=24 changed_mid_flight=24 changed_after_ack=24 wrong_floor=24 fresh_support_refused=48"
    historical = "generated_ground_jump_arrivals=24 unsupported_landing=24 unknown_landing=24 wrong_landing=24 cancelled=24"
    with zipfile.ZipFile(root / "evidence.zip") as z:
        manifest = json.loads(z.read("MANIFEST.json"))
        assert set(z.namelist()) == set(manifest) | {"MANIFEST.json"}
        for name, entry in manifest.items():
            data = z.read(name)
            assert len(data) == entry["bytes"] and sha(data) == entry["sha256"], name
        for label, name in q["receipts"].items():
            receipt = json.loads(z.read(name))
            assert not receipt["selection"]["java"] and not receipt["selection"]["python"]
            prefix = str(Path(name).parent).replace("\\", "/")
            if label == "source-limit":
                assert not receipt["passed"] and not next(s for s in receipt["stages"] if s["name"] == "build")["passed"]
                assert b"has 608 lines" in z.read(prefix + "/build.log")
                continue
            xml = ET.fromstring(z.read(prefix + "/tests.xml"))
            cases = {c.get("name"): c for c in xml.iter("testcase")}
            if label == "fixture-protocol-error":
                assert not receipt["passed"] and b"host terminal acknowledgement" in z.read(prefix + "/tests.log")
                continue
            if label == "red":
                assert not receipt["passed"] and set(cases) == terminal_names | {"rgn.engine-driven-interruption"}
                assert all(c.find("failure") is not None for c in cases.values())
                for n in terminal_names:
                    assert red in cases[n].find("system-out").text
                assert "interrupted or failed is not arrival" in cases["rgn.engine-driven-interruption"].find("system-out").text
                continue
            assert receipt["passed"] and all(s["passed"] for s in receipt["stages"])
            assert set(cases) == set(receipt["selected_tests"]) == expected
            assert all(c.find("failure") is None for c in cases.values())
            for n in terminal_names:
                assert cases[n].find("system-out").text.strip() == green
            for n in ["rgn.ground-jump-publication", "rgn.ground-jump-owned-publication"]:
                assert cases[n].find("system-out").text.strip() == publication
            assert cases["rgn.ground-jump-journey"].find("system-out").text.strip() == historical
            output = cases["rgn.engine-driven-interruption"].find("system-out").text
            if label == "windows-initial":
                assert "physical interruption before landing and recovery passed" in output
                continue
            assert "This part of the test output was removed" in output
            full = z.read("scratch/" + ("windows-final" if label == "windows" else "linux") + "-ctest-full.log").decode()
            assert full.count("physical interruption before landing and recovery passed") == 14
            assert full.count("fresh observation preserved") == full.count("queued interruption cancelled") == 2
            assert full.count("terminal_world_notification_preserved") == 8
        review = json.loads(z.read("scratch/review-final/result.json"))
        expected_failures = {"cognitive-2", "cognitive-7", "baseline-cognitive-2", "baseline-cognitive-7"}
        assert {v["name"] for v in review["runs"] if v["exit_code"]} == expected_failures
        assert len(review["runs"]) == 21 and not review["passed"]
        for i, expected_finding in [(2, ("replace", "30", "25")), (7, ("replay", "66", "25"))]:
            results = []
            for prefix in ["cognitive-", "baseline-cognitive-"]:
                log = z.read("scratch/review-final/" + prefix + str(i) + ".log").decode()
                results.append(re.findall(r"error: function '([^']+)' has cognitive complexity of (\d+) \(threshold (\d+)\)", log))
            assert results == [[expected_finding], [expected_finding]]
        memory = json.loads(z.read("scratch/memory/result.json"))
        assert memory["passed"] and len(memory["runs"]) == 2
        for run in memory["runs"]:
            assert run["exit_code"] == 0
            log = z.read("scratch/memory/" + run["name"] + ".stderr.log")
            assert b"ERROR SUMMARY: 0 errors" in log
            assert b"in use at exit: 0 bytes in 0 blocks" in log
        for name in ("config/navigation.schema.json", "native/include/rgn/native_api.h", "native/cmake/check_source_size.cmake"):
            assert z.read("before/" + name).replace(b"\r\n", b"\n") == z.read("after/" + name).replace(b"\r\n", b"\n")
        def projected_body(name):
            text = z.read(name).decode().replace("\r\n", "\n")
            start = text.index("{", text.index("NavigationEngineFrame requestFrame("))
            depth = 0
            for end in range(start, len(text)):
                if text[end] == "{":
                    depth += 1
                elif text[end] == "}":
                    depth -= 1
                    if depth == 0:
                        return [line.strip() for line in text[start:end + 1].splitlines()]
            raise AssertionError("unterminated projection body")
        assert projected_body("before/native/src/engine/navigation_engine_agents.cpp") == projected_body("after/native/src/engine/navigation_playback.cpp")
        for name, digest in q["source_sha256"].items():
            assert sha(z.read("after/" + name).replace(b"\r\n", b"\n")) == digest
            if check_source:
                assert sha((root.parents[3] / name).read_bytes().replace(b"\r\n", b"\n")) == digest
    print("terminal-ground-invalidation: scoped red/green, 480 terminal cases per OS, legacy matrices and model journeys verified; inherited cognitive refusals retained")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--check-source", action="store_true")
    verify(parser.parse_args().check_source)
