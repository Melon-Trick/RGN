"""Verify retained scope-composition evidence; optionally verify the current sources."""

import argparse
import hashlib
import json
from pathlib import Path
import xml.etree.ElementTree as ET
import zipfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--current", action="store_true")
    args = parser.parse_args()
    directory = Path(__file__).resolve().parent
    root = directory.parents[3]
    qualification = json.loads((directory / "qualification.json").read_text(encoding="utf-8"))
    digest = lambda value: hashlib.sha256(value).hexdigest()
    archive = directory / "evidence.zip"
    assert digest(archive.read_bytes()) == qualification["archive_sha256"]
    with zipfile.ZipFile(archive) as evidence:
        assert len(evidence.namelist()) == len(set(evidence.namelist()))
        assert set(evidence.namelist()) == set(qualification["entries"])
        for name, expected in qualification["entries"].items():
            assert digest(evidence.read(name)) == expected, name

        def read(name):
            return evidence.read(name).decode(encoding="utf-8", errors="replace")

        tools = json.loads(read("tools/regression.json"))
        combined = json.loads(read("studio-java/regression.json"))
        assert tools["passed"] and combined["passed"]
        assert [stage["name"] for stage in tools["stages"]] == ["diff", "revision", "python"]
        assert [stage["name"] for stage in combined["stages"]] == ["diff", "revision", "build", "catalog", "tests", "java"]
        assert all(stage["passed"] for stage in combined["stages"])
        assert combined["scopes"] == ["stationary-cohort-publication", "bindings"]
        assert combined["requested_scope"] == ["stationary-cohort-publication", "bindings", "bindings"]
        assert combined["tests"] == qualification["native_contracts"] == 13
        assert len(combined["selection"]["targets"]) == 5
        assert combined["selection"]["java"] and combined["publication"]
        assert not combined["performance_gate"]
        junit = ET.fromstring(evidence.read("studio-java/tests.xml"))
        cases = junit.findall(".//testcase")
        assert len(cases) == len({case.attrib["name"] for case in cases}) == 13
        assert not junit.findall(".//failure") and not junit.findall(".//error") and not junit.findall(".//skipped")
        assert {case.attrib["name"] for case in cases} == set(combined["selected_tests"])
        java_stage = next(stage for stage in combined["stages"] if stage["name"] == "java")
        assert java_stage["command"].count("nativeTest") == 1
        assert java_stage["command"].count("verifyPublication") == 1
        assert "RGN Java binding test suite passed" in read("studio-java/java.log")
        assert "BUILD SUCCESSFUL" in read("studio-java/java.log")
        assert "ninja: no work to do." in read("studio-java/build.log")
        assert "Ran 188 tests" in read("tools/python.log")
        assert "OK (skipped=2)" in read("tools/python.log")
        assert "Ran 17 tests" in read("linux-unit.log") and "\nOK" in read("linux-unit.log")
        assert not json.loads(read("rejected-tools-test/regression.json"))["passed"]
        assert "FAILED (errors=11, skipped=2)" in read("rejected-tools-test/python.log")
        assert '"scope": "bindings"' in read("red-composition.log")
        assert "editor-cohort-publication" not in read("red-composition.log")
        assert json.loads(read("red-inventory.json"))["exit_code"] == 2
        for name in ("mixed-auto", "empty-filter"):
            assert json.loads(read(name + ".json"))["exit_code"] == 2
        assert not read("unchanged-sdk.log").strip()
        assert "main repository only" in read("ide.log")
    if args.current:
        assert qualification["source_line_endings"] == "LF"
        for name, expected in qualification["source_sha256"].items():
            assert digest((root / name).read_bytes().replace(b"\r\n", b"\n")) == expected, name
    print("SDK development evidence: 3 categories verified" + ("; current sources match" if args.current else ""))


if __name__ == "__main__":
    main()
