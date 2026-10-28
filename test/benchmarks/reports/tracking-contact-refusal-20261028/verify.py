"""Verify retained targeted evidence without executing navigation."""

import argparse
import hashlib
import io
import json
from pathlib import Path
import tarfile
import xml.etree.ElementTree as ET


def digest(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--check-source", action="store_true")
    args = parser.parse_args()
    report = Path(__file__).resolve().parent
    qualification = json.loads((report / "qualification.json").read_text())
    archive = (report / "evidence.tar.xz").read_bytes()
    assert digest(archive) == qualification["archive_sha256"]
    with tarfile.open(fileobj=io.BytesIO(archive), mode="r:xz") as stream:
        files = {
            item.name: stream.extractfile(item).read()
            for item in stream.getmembers()
            if item.isfile()
        }
    manifest = json.loads(files.pop("MANIFEST.json"))
    assert {name: digest(data) for name, data in files.items()} == manifest
    expected = {
        "rgn.controller-lookahead",
        "rgn.controller-lookahead.hermite",
        "rgn.controller-lookahead.catmull",
        "rgn.controller-lookahead.natural",
    }
    windows = [
        data
        for name, data in files.items()
        if name.startswith("owner/final-windows/") and name.endswith("tests.xml")
    ]
    assert len(windows) == 1
    cases = list(ET.fromstring(windows[0]).iter("testcase"))
    assert {case.attrib["name"] for case in cases} == expected
    for case in cases:
        assert case.find("failure") is None and case.find("error") is None
        output = case.findtext("system-out") or ""
        assert "unavoidable_contact_refusals=48 categories=5" in output
        assert "physical_lookahead_journeys=96 stop_resume_cycles=192" in output
        if case.attrib["name"] == "rgn.controller-lookahead":
            assert "anchored_approach_journeys=576" in output
    for variant in ("diagnostic", "reactive-only"):
        receipts = [
            json.loads(data)
            for name, data in files.items()
            if name.startswith("owner/" + variant + "/") and name.endswith("regression.json")
        ]
        assert len(receipts) == 1 and not receipts[0]["passed"]
    windows_restore = json.loads(files["owner/restoration.json"])
    assert windows_restore["windows_native_sha256"] == windows_restore["expected_windows_native_sha256"]
    with tarfile.open(fileobj=io.BytesIO(files["owner/linux-evidence.tar.xz"]), mode="r:xz") as stream:
        linux = {item.name: stream.extractfile(item).read() for item in stream if item.isfile()}
    linux_manifest = json.loads(linux.pop("manifest.json"))
    assert {name: digest(data) for name, data in linux.items()} == linux_manifest
    log = linux["LastTest.log"].decode()
    assert log.count("Test Passed.") == 4
    assert log.count("unavoidable_contact_refusals=48 categories=5") == 4
    assert log.count("physical_lookahead_journeys=96 stop_resume_cycles=192") == 4
    assert log.count("anchored_approach_journeys=576") == 1
    metadata = json.loads(linux["qualification.json"])
    assert metadata["linux_native_sha256"] == metadata["expected_linux_native_sha256"]
    assert all(command["exit_code"] == 0 for command in metadata["commands"].values())
    sources = qualification["source_sha256_lf"]
    assert metadata["source_sha256_lf"] == sources["native/tests/controller_lookahead_tests.cpp"]
    for name, expected_hash in sources.items():
        assert digest(files["source/" + name]) == expected_hash
        if name != "native/tests/controller_lookahead_tests.cpp":
            assert digest(files["owner/baseline/" + name].replace(b"\r\n", b"\n")) == expected_hash
        if args.check_source:
            assert digest((report.parents[3] / name).read_bytes().replace(b"\r\n", b"\n")) == expected_hash
    for row in json.loads(files["owner/refusal-analysis.json"]):
        assert row["excess_over_wall_gap"] > 1e-5
        assert row["maximum_lateral_displacement"] < row["connector_gap_lower"]
    assert qualification["remaining"] == {"checked": 128, "total": 222, "open": 94}
    assert qualification["production_change"] is False
    assert qualification["recast_replayed"] is False
    print("Verified: four targeted tests per OS, 192 refusals per OS; production restored.")


if __name__ == "__main__":
    main()
