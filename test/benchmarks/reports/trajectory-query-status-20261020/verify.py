"""Verify retained protocol/platform evidence; this is no global navigation qualification."""
import hashlib
import json
from pathlib import Path
import re
import sys
import tarfile
import xml.etree.ElementTree as ET


def verify(folder):
    proof = json.loads((folder / "qualification.json").read_text(encoding="utf-8"))
    archive = folder / proof["archive"]["file"]
    assert archive.stat().st_size == proof["archive"]["bytes"]
    assert hashlib.sha256(archive.read_bytes()).hexdigest() == proof["archive"]["sha256"]
    manifest = {row["name"]: row for row in proof["manifest"]}
    assert len(manifest) == len(proof["manifest"])
    selected, seen = {}, set()
    with tarfile.open(archive, "r|gz") as stream:
        for member in stream:
            assert member.isfile() and member.name in manifest and member.name not in seen
            data = stream.extractfile(member).read()
            expected = manifest[member.name]
            assert len(data) == expected["bytes"]
            assert hashlib.sha256(data).hexdigest() == expected["sha256"]
            seen.add(member.name)
            if member.name.endswith((".json", ".xml", ".log", ".h")):
                selected[member.name] = data
    assert seen == manifest.keys()

    def read(name):
        return json.loads(selected[name])

    comment = read("header-comment-identity.json")
    headers = [selected["comment-identity/" + role + ".h"] for role in ("before", "after")]
    for role, header in zip(("before", "after"), headers):
        assert hashlib.sha256(header).hexdigest() == comment[role + "_sha256"]
    tokens = lambda data: b"".join(re.sub(rb"/\*.*?\*/|//[^\n]*", b"", data, flags=re.S).split())
    assert tokens(headers[0]) == tokens(headers[1])

    required = {"rgn.trajectory-segment-query", "rgn.c-api-segment-query",
                "rgn.editor-stationary-guidance", "rgn.ground-motion-corpus",
                "rgn.editor-replan-corpus", "rgn.numeric-default-baseline",
                "rgn.provider-services", "rgn.immutable-provider-api", "rgn.c-api-exports"}
    for platform, count in proof["platform_tests"].items():
        receipts = [(name, read(name)) for name in selected
                    if name.startswith(platform + "/") and name.endswith("/regression.json")]
        passed = [(name, receipt) for name, receipt in receipts if receipt["passed"]]
        assert len(passed) == 1
        name, receipt = passed[0]
        assert receipt["tests"] == count and required <= set(receipt["selected_tests"])
        assert receipt["publication"] and next(s for s in receipt["stages"] if s["name"] == "java")["passed"]
        root = ET.fromstring(selected[name.rsplit("/", 1)[0] + "/tests.xml"])
        cases = root.findall(".//testcase")
        assert len(cases) == count
        assert {case.get("name") for case in cases} == set(receipt["selected_tests"])
        assert all(case.find(tag) is None for case in cases for tag in ("failure", "error", "skipped"))
    dispatch = read("dispatch-identity.json")
    assert dispatch["passed"] and dispatch["old_ports"] == 556 and dispatch["new_ports"] == 557
    assert not dispatch["changed"] and not dispatch["removed"]
    assert dispatch["added"] == {"constraint_classify_segment": "rgn_navigation_constraint_classify_segment"}
    review = read("clang/qualification.json")
    assert review["passed"] and len(review["rows"]) == 6 and all(row["exit"] == 0 for row in review["rows"])
    stairs = read("studio-modes/qualification.json")
    assert stairs["passed"] and [row["steps"] for row in stairs["rows"]] == [724, 731]
    assert all(all(row["same"].values()) for row in stairs["rows"])
    forecasts = [read(name) for name in selected
                 if name.startswith("sdk-replays/") and name.endswith("/qualification.json")]
    assert len(forecasts) == 1 and forecasts[0]["passed"] and forecasts[0]["totals"] == {"0": 47, "1": 50}
    identity = read("sdk-identity.json")
    assert identity["passed"] and len(identity["rows"]) == 8
    assert all(row["identical"] for row in identity["rows"])
    assert b"ERROR SUMMARY: 0 errors" in selected["memcheck.log"]
    assert b"All heap blocks were freed" in selected["memcheck.log"]
    assert proof["numeric_baseline"] == 164 and proof["goal_closed"] is False
    print("Retained protocol evidence verified:", len(seen), "files; platforms", proof["platform_tests"])


if __name__ == "__main__":
    verify(Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parent)
