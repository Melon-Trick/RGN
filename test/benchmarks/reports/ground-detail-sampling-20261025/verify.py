"""Verify the bounded edge-count evidence and restored historical regressions."""
from pathlib import Path
import argparse
import csv
import hashlib
import io
import json
import tarfile
import xml.etree.ElementTree as ET
import zipfile

parser = argparse.ArgumentParser()
parser.add_argument("--check-source",action="store_true")
args = parser.parse_args()
base = Path(__file__).resolve().parent
repo = base.parents[3]
digest = lambda data:hashlib.sha256(data).hexdigest()
canonical = lambda value:json.dumps(value,sort_keys=True,separators=(",",":")).encode()
manifest = json.loads((base/"manifest.json").read_text(encoding="utf-8"))
assert manifest["qualified"] and not manifest["remaining"]["global_complete"]
entries = {r["path"]:r for r in manifest["evidence"]}
assert len(entries) == len(manifest["evidence"]) == manifest["archive"]["files"]
assert sum(r["bytes"] for r in entries.values()) == manifest["archive"]["decoded_bytes"]
archive_path = base/"evidence.zip"
assert digest(archive_path.read_bytes()) == manifest["archive"]["sha256"]
meta,kept,normalized,spreadsheets = {},{},{},{}
prefixes = {"windows":"unit/corpus-windows/","linux":"unit/rgn-detail-corpus-p85ghhyv/"}
with zipfile.ZipFile(archive_path) as outer:
    assert outer.namelist() == ["payload.tar.xz"]
    with outer.open("payload.tar.xz") as stream:
        assert hashlib.file_digest(stream,"sha256").hexdigest() == manifest["archive"]["payload_sha256"]
    with outer.open("payload.tar.xz") as stream,tarfile.open(fileobj=stream,mode="r|xz") as archive:
        seen = set()
        for member in archive:
            assert member.isfile() and member.name in entries and member.name not in seen
            row = entries[member.name]
            data = archive.extractfile(member).read()
            assert len(data) == member.size == row["bytes"] and digest(data) == row["sha256"]
            seen.add(member.name)
            if member.name.startswith("00-meta/"):
                meta[Path(member.name).stem] = json.loads(data)
            elif member.name.startswith("source-final/"):
                if args.check_source:
                    assert digest((repo/member.name[len("source-final/"):]).read_bytes()) == row["sha256"]
                kept[member.name] = data
            elif member.name.endswith(("tests.xml","java.log","memcheck.log","asan.log","public-1e20-1.3.log",
                                       "routes-before.txt","routes-after.txt","edge-counts.csv","JavaGroundDetailSamplingTest.java")):
                kept[member.name] = data
            for host,prefix in prefixes.items():
                if not member.name.startswith(prefix):
                    continue
                name = member.name[len(prefix):]
                if "-capture" not in name:
                    continue
                if name.endswith(".json"):
                    value = json.loads(data)
                    timing = value.pop("timings_ms")
                    assert set(timing) == {"reference_build","reference_query","stream_build","stream_query"}
                    review = next(r for r in meta["corpus-"+host]["review"] if name.startswith(r["case"]+"-"))
                    mapping = {int(k):v for k,v in review["source_identity_bijection"].items()}
                    assert len(set(mapping.values())) == len(mapping)
                    if "-reference-capture" in name:
                        for role in ("reference","streamed"):
                            for cell in value[role]["corridor"]:
                                cell["source"] = mapping[cell["source"]]
                    normalized[(host,name)] = digest(canonical(value))
                elif name.endswith(".csv"):
                    cells = list(csv.DictReader(io.StringIO(data.decode("utf-8"))))
                    assert cells and all("query_ms" in r for r in cells)
                    for item in cells:
                        item.pop("query_ms")
                    spreadsheets[(host,name)] = digest(canonical(cells))
        assert seen == set(entries)
for name,expected in meta["source"]["inputs"].items():
    assert digest(kept["source-final/"+name]) == expected
assert len(meta["declarations"]["public_headers"]) == 193 and len(meta["declarations"]["configuration"]) == 3
if args.check_source:
    for name,expected in {**meta["declarations"]["public_headers"],**meta["declarations"]["configuration"]}.items():
        assert digest((repo/name).read_bytes()) == expected
development = {
 "windows":"unit/windows/20261025-004232-be7c6cfc/",
 "linux":"unit/rgn-detail-development-diq5kz5w/development/20261025-004236-1482bda6/",
 "refresh-windows":"unit/refresh-windows/20261025-004849-08b5dbdd/",
 "refresh-linux":"unit/rgn-detail-refresh-v4ukgt0b/development/20261025-004851-22811070/",
 "studio":"unit/studio-windows/20261025-005358-be4b64d0/"
}
for name,prefix in development.items():
    row = meta[name]
    expected_count = 36 if name in ("windows","linux") else 6 if name == "studio" else 1
    assert row["tests"] == len(row["selected_tests"]) == expected_count
    cases = ET.fromstring(kept[prefix+"tests.xml"]).findall(".//testcase")
    assert len(cases) == expected_count and {r.attrib["name"] for r in cases} == set(row["selected_tests"])
    assert not any(r.find(tag) is not None for r in cases for tag in ("failure","error","skipped"))
    assert all(r["passed"] for r in row["stages"] if r["name"] != "java")
    if name in ("windows","linux"):
        assert not row["passed"] and "spotlessJavaCheck FAILED" in kept[prefix+"java.log"].decode()
    else:
        assert row["passed"]
java_prefixes = {
 "windows":"unit/java-only-windows/20261025-005949-b46086c8/",
 "linux":"unit/rgn-detail-java-ybxegd2j/development/20261025-005950-1357546d/"
}
for host,prefix in java_prefixes.items():
    assert meta["java-"+host]["passed"] and all(r["passed"] for r in meta["java-"+host]["stages"])
    text = kept[prefix+"java.log"].decode("utf-8")
    assert text.count("Ground detail sampling FFM: 9 builds and Engine publications") == 1
    assert "BUILD SUCCESSFUL" in text and "RGN Java binding test suite passed" in text
old = "bindings/java/src/test/java/fr/vriege/rgn/JavaGroundDetailSamplingTest.java"
assert kept["source-final/"+old] == kept["unit/before/"+old]
suite = kept["source-final/bindings/java/src/test/java/fr/vriege/rgn/JavaBindingTestSuite.java"].decode()
assert suite.count("JavaGroundDetailSamplingTest.run();") == suite.count("JavaGroundDetailEdgeCountTest.run();") == 1
red = kept["unit/rgn-ground-detail-sanitize-nukbi_b8/public-1e20-1.3.log"].decode()
green = kept["unit/rgn-ground-detail-sanitize-q4pw52_e/public-1e20-1.3.log"].decode()
assert "runtime error: inf is outside the range" in red
assert "runtime error:" not in green and "status=0 polygons=1" in green
assert meta["strict"]["passed"] and len(meta["strict"]["rows"]) == 3
assert all(r["exit"] == 0 for r in meta["strict"]["rows"])
assert meta["memory"]["passed"] and all(r["exit"] == 0 for r in meta["memory"]["rows"])
memory = kept["unit/rgn-detail-memory-64belxu2/memcheck.log"].decode()
for text in ("6,377 allocs, 6,377 frees","in use at exit: 0 bytes in 0 blocks","ERROR SUMMARY: 0 errors",
             "detail edge count: 67600 ordinary comparisons","detail scaled publication: 27 builds"):
    assert text in memory,text
pairs = csv_pairs = 0
for host in ("windows","linux"):
    receipt = meta["corpus-"+host]
    assert receipt["passed"] and receipt["pairs"] == 104
    for review in receipt["review"]:
        for row in review["normalized"]:
            assert normalized[(host,row["reference"])] == normalized[(host,row["candidate"])] == row["sha256"]
            pairs += 1
        rows = [n for h,n in spreadsheets if h == host and n.startswith(review["case"]+"-reference-capture")]
        assert len(rows) == review["csv_pairs"]
        for name in rows:
            assert spreadsheets[(host,name)] == spreadsheets[(host,name.replace("-reference-capture","-candidate-capture",1))]
            csv_pairs += 1
assert pairs == 208 and csv_pairs == 24 and len(normalized) == 416 and len(spreadsheets) == 48
for row in meta["members"]["rows"]:
    a = {r["name"]:r["sha256"] for r in row["before"]}
    b = {r["name"]:r["sha256"] for r in row["after"]}
    assert set(a) == set(b) and len(a) == 427
    assert {n for n in a if a[n] != b[n]} == set(row["changed"]) and len(row["changed"]) == 1
for row in meta["before-lint-archives"]:
    assert row["sha256"] == meta["corpus-"+row["host"]]["native_archives"]["candidate"]
bench = meta["benchmarks"]
assert bench["passed"] and not bench["failures"] and len(bench["rows"]) == 21
assert sum(r["identical"] for r in bench["rows"]) == 18
absolute = [r for r in bench["stages"] if r["name"].startswith("absolute-")]
assert len(absolute) == 42 and all(r["passed"] for r in absolute)
assert all(r["timing"]["passed"] for r in bench["benchmarks"].values())
assert bench["streaming_query_timing"]["passed"] and not bench["streaming_query_timing"]["ceiling_violations"]
assert bench["streaming_query_timing"]["ceiling_ms"] == 320
assert meta["routes"]["passed"] and meta["routes"]["route_cases"] == 29
prefix = "unit/rgn-detail-serialization-21jct42r/"
assert kept[prefix+"routes-before.txt"] == kept[prefix+"routes-after.txt"]
assert digest(kept[prefix+"routes-before.txt"]) == meta["routes"]["sha256"]
table = list(csv.DictReader(io.StringIO(kept["unit/edge-counts.csv"].decode())))
assert len(table) == 6 and all(r["after"] == "3" and r["limit"] == "31" for r in table)
assert digest((base/"edge-counts.png").read_bytes()) == entries["visual/edge-counts.png"]["sha256"]
print("Verified edge sampling: numerical red/green,72+2 native contracts,restored Java regression/final FFM,208 Recast pairs,21 benchmarks,29 routes,memory")
