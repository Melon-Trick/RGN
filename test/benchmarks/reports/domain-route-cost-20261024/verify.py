"""Verify retained evidence without extracting SDKs or raw captures."""
import argparse
import csv
import hashlib
import io
import json
from pathlib import Path
import tarfile
from zipfile import ZipFile
import xml.etree.ElementTree as ET

BASE = Path(__file__).resolve().parent
ROOT = BASE.parents[3]

def digest(data):
    return hashlib.sha256(data).hexdigest()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check-source", action="store_true")
    args = parser.parse_args()
    manifest = json.loads((BASE / "manifest.json").read_text(encoding="utf-8"))
    outer = (BASE / "evidence.zip").read_bytes()
    assert digest(outer) == manifest["archive"]["zip_sha256"]
    with ZipFile(io.BytesIO(outer)) as zipped:
        assert zipped.namelist() == ["payload.tar.xz"] and zipped.testzip() is None
        payload = zipped.read("payload.tar.xz")
    assert digest(payload) == manifest["archive"]["payload_sha256"]
    expected = {row["path"]: row for row in manifest["evidence"]}
    retained, normalized, csv_pairs = {}, {}, {}
    with tarfile.open(fileobj=io.BytesIO(payload), mode="r:xz") as archive:
        members = archive.getmembers()
        assert len(members) == len(expected) == manifest["archive"]["members"]
        assert {member.name for member in members} == set(expected)
        for prefix in ["unit/corpus-windows/", "unit/rgn-route-cost-corpus-beejmizt/"]:
            result = json.loads(archive.extractfile(prefix + "qualification.json").read())
            assert result["passed"] and result["pairs"] == 104
            for case in result["review"]:
                mapping = {int(key): value for key, value in case["source_identity_bijection"].items()}
                assert len(set(mapping.values())) == len(mapping)
                for pair in case["normalized"]:
                    normalized[prefix + pair["reference"]] = (True, pair["sha256"], mapping)
                    normalized[prefix + pair["candidate"]] = (False, pair["sha256"], mapping)
        for member in members:
            assert member.isfile()
            content = archive.extractfile(member).read()
            row = expected[member.name]
            assert len(content) == row["bytes"] and digest(content) == row["sha256"], member.name
            if member.name in normalized:
                reference, checksum, mapping = normalized[member.name]
                document = json.loads(content)
                assert set(document.pop("timings_ms")) == {
                    "reference_build", "reference_query", "stream_build", "stream_query"}
                if reference:
                    for role in ["reference", "streamed"]:
                        for cell in document[role]["corridor"]:
                            cell["source"] = mapping[cell["source"]]
                assert digest(json.dumps(document, sort_keys=True, separators=(",", ":")).encode()) == checksum
            elif "-capture" in member.name and member.name.endswith(".csv"):
                rows = list(csv.DictReader(io.StringIO(content.decode("utf-8"))))
                assert rows
                for item in rows:
                    assert "query_ms" in item
                    item.pop("query_ms")
                key = member.name.replace("-candidate-capture", "-reference-capture")
                value = digest(json.dumps(rows, sort_keys=True).encode())
                if key in csv_pairs:
                    assert csv_pairs.pop(key) == value
                else:
                    csv_pairs[key] = value
            elif member.name.endswith((".log", ".xml", "qualification.json", "regression.json")) or member.name in [
                "unit/candidate-source.json", "unit/archive-member-comparison.json", "unit/include-cleanup-identities.json",
                "unit/rgn-route-cost-perf-s8z39a34/rendering.json"]:
                retained[member.name] = content
    assert len(normalized) == 416 and not csv_pairs
    tests = [
        ("unit/after-windows/20261024-222942-d8e9a836/tests.xml", 17),
        ("unit/rgn-domain-route-after-fbvof29s/development/20261024-222943-1548b3e2/tests.xml", 17),
        ("unit/cleanup-windows/20261024-224826-0821a25e/tests.xml", 4),
        ("unit/rgn-domain-route-cleanup-21vgdxrk/development/20261024-224827-f6948785/tests.xml", 4)]
    for path, count in tests:
        cases = ET.fromstring(retained[path]).findall(".//testcase")
        assert len(cases) == count and len({case.attrib["name"] for case in cases}) == count
        assert all(case.find(kind) is None for case in cases for kind in ["failure", "error", "skipped"])
        assert b"SUMMARY cases=2352 failures=0 pruning_required=1" in retained[path]
    for path in ["unit/java-only-windows/20261024-225138-fa0b3291/java.log",
                 "unit/rgn-domain-route-after-fbvof29s/development/20261024-222943-1548b3e2/java.log"]:
        assert b"RGN Java binding test suite passed" in retained[path] and b"BUILD SUCCESSFUL" in retained[path]
    bench = json.loads(retained["unit/rgn-route-cost-benchmarks-e60mi8k7/regression.json"])
    assert bench["passed"] and not bench["failures"] and len(bench["rows"]) == 21
    assert sum(row["identical"] for row in bench["rows"]) == 17
    assert all(stage["passed"] for stage in bench["stages"])
    assert len(bench["benchmarks"]) == 4
    for value in bench["benchmarks"].values():
        assert value["timing"]["verdict"] == "passed" and value["timing"]["reference_control"]["passed"]
    timing = bench["streaming_query_timing"]
    assert timing["ceiling_ms"] == 320 and timing["passed"] and not timing["ceiling_violations"]
    routes = json.loads(retained["unit/rgn-route-cost-serialization-shq4nut3/qualification.json"])
    assert routes["passed"] and routes["route_cases"] == 29
    memory = retained["unit/rgn-route-cost-memory-5jkqgokr/memcheck2352.log"]
    assert b"183,613 allocs, 183,613 frees" in memory and b"ERROR SUMMARY: 0 errors" in memory
    assert b"in use at exit: 0 bytes in 0 blocks" in memory
    assert b"SUMMARY cases=2352 failures=576 pruning_required=1" in retained["unit/red-expanded-windows/pruning-red.log"]
    identity = json.loads(retained["unit/include-cleanup-identities.json"])
    assert identity["static_archives_identical"]
    archives = json.loads(retained["unit/archive-member-comparison.json"])
    for row in archives["rows"]:
        assert row["before_count"] == row["after_count"] == 427 and len(row["changed"]) == 2
        assert not row["added"] and not row["removed"]
    graph = json.loads(retained["unit/rgn-route-cost-perf-s8z39a34/rendering.json"])
    assert all(value["lost_samples"] == 0 and value["samples"] > 0 for value in graph["roles"].values())
    if args.check_source:
        sources = json.loads(retained["unit/candidate-source.json"])
        for row in sources["files"]:
            assert digest((ROOT / row["path"]).read_bytes()) == row["after_sha256"], row["path"]
        public = json.loads((BASE / "public-inputs.json").read_text(encoding="utf-8"))
        for path, checksum in {**public["public_headers"], **public["configuration"]}.items():
            assert digest((ROOT / path).read_bytes()) == checksum, path
    print("Verified884members,208pairedcaptures,29routes,17+4contracts/OS,FFM,21benchmarks,memory and selected profiles;global remaining stays open.")

if __name__ == "__main__":
    main()
