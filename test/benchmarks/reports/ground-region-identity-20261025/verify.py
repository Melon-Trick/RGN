"""Verify shared region identity domain, original red cases and preserved consumers."""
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
prefixes = {"windows":"unit/corpus-windows/","linux":"unit/rgn-region-corpus-4mawc0lq/"}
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
            elif member.name.endswith(("tests.xml", ".log", ".callgrind", ".csv", ".java", ".cpp", ".h", "routes-before.txt", "routes-after.txt")):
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
 "windows":"unit/windows/20261025-023442-53fcb4ac/",
 "linux":"unit/rgn-region-development-hum3avqc/development/20261025-023444-71d8246d/",
 "studio":"unit/studio-windows/20261025-023637-ab4dafbc/"
}
for name,prefix in development.items():
    row = meta[name]
    expected_count = 6 if name == "studio" else 36
    assert row["passed"] and row["tests"] == len(row["selected_tests"]) == expected_count
    cases = ET.fromstring(kept[prefix+"tests.xml"]).findall(".//testcase")
    assert len(cases) == expected_count and {r.attrib["name"] for r in cases} == set(row["selected_tests"])
    assert not any(r.find(tag) is not None for r in cases for tag in ("failure","error","skipped"))
    assert all(r["passed"] for r in row["stages"])
    if name != "studio":
        owner = next(r for r in cases if r.attrib["name"] == "rgn.ground-compact-capacity")
        assert "region identity: 36 native boundary/axis/border/policy cases" in owner.find("system-out").text
        java = kept[prefix+"java.log"].decode("utf-8")
        assert "BUILD SUCCESSFUL" in java and "RGN Java binding test suite passed" in java
assert meta["strict"]["passed"] and len(meta["strict"]["rows"]) == 4
assert all(r["exit"] == 0 for r in meta["strict"]["rows"])
initial = meta["strict-initial"]
assert not initial["passed"] and initial["rows"][-1]["exit"] != 0
assert digest(kept["unit/header-before-direct-include.h"]) == initial["rows"][-1]["sha256"]
red_test = kept["unit/rgn-region-regression-red-ri7hide9/test.log"].decode()
assert meta["red-regression"]["expected_failure"] and meta["red-regression"]["exit"] != 0
assert red_test.count("unencodable regions refuse without maxRegions/span publication") == 4
assert meta["red-regression"]["source_sha256"] == meta["source"]["inputs"]["native/tests/ground_compact_capacity_tests.cpp"]
def values(text):
    return {k:int(v) for k,v in (item.split("=") for item in text.strip().split())}
assert len(meta["red"]["rows"]) == len(meta["green"]["rows"]) == 6
for old,new in zip(meta["red"]["rows"],meta["green"]["rows"],strict=True):
    assert (old["count"],old["mode"]) == (new["count"],new["mode"])
    name = str(old["count"])+"-"+str(old["mode"])+".log"
    assert kept["unit/rgn-region-identity-red-gc3irrgw/"+name].decode() == old["output"]
    assert kept["unit/rgn-region-identity-green-sq9kkb9_/"+name].decode() == new["output"]
    a,b = values(old["output"]),values(new["output"])
    assert old["exit"] == new["exit"] == 0 and a["distance"] == b["distance"] == 2
    assert b["border"] == 0
    if old["mode"] == 0 and old["count"] >= 32768:
        assert a["result"] == 1 and a["border"] == (9 if old["count"] == 32768 else 2097)
        assert b["result"] == b["maxRegions"] == 0 and b["zero"] == 9*old["count"]
    else:
        assert a == b
memory = meta["memory"]
assert memory["passed"] and all(r["exit"] == 0 for r in memory["rows"])
assert len(memory["memories"]) == 5
assert sum(r["allocs"] for r in memory["memories"]) == sum(r["frees"] for r in memory["memories"]) == 32889
assert sum(r["cumulative_bytes"] for r in memory["memories"]) == 72595911
prefix = "unit/rgn-region-memory-n9zn658f/"
assert "region identity: 36 native boundary/axis/border/policy cases" in kept[prefix+"asan.log"].decode()
for row in memory["memories"]:
    log = kept[prefix+"memcheck-"+str(row["count"])+"-"+str(row["mode"])+".log"].decode()
    assert "in use at exit: 0 bytes in 0 blocks" in log and "ERROR SUMMARY: 0 errors" in log
    assert values(next(line for line in log.splitlines() if line.startswith("count="))) == row["output"]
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
    assert {n for n in a if a[n] != b[n]} == set(row["changed"]) and len(row["changed"]) == 2
bench = meta["benchmarks"]
assert bench["passed"] and not bench["failures"] and len(bench["rows"]) == 21
assert sum(r["identical"] for r in bench["rows"]) == 18
absolute = [r for r in bench["stages"] if r["name"].startswith("absolute-")]
assert len(absolute) == 42 and all(r["passed"] for r in absolute)
assert all(r["timing"]["passed"] for r in bench["benchmarks"].values())
assert bench["streaming_query_timing"]["passed"] and not bench["streaming_query_timing"]["ceiling_violations"]
assert bench["streaming_query_timing"]["ceiling_ms"] == 320
assert meta["routes"]["passed"] and meta["routes"]["route_cases"] == 29
prefix = "unit/rgn-region-serialization-vlal86o8/"
assert kept[prefix+"routes-before.txt"] == kept[prefix+"routes-after.txt"]
assert digest(kept[prefix+"routes-before.txt"]) == meta["routes"]["sha256"]
table = list(csv.DictReader(io.StringIO(kept["unit/region-domain.csv"].decode())))
assert len(table) == 6 and sum(int(row["after border"]) for row in table) == 0
assert digest((base/"region-domain.png").read_bytes()) == entries["visual/region-domain.png"]["sha256"]
for row in meta["reference"]["files"]:
    assert row["sha256"] == meta["corpus-"+row["host"]]["native_archives"]["reference"]
assert meta["memory"]["native_archive_sha256"] == meta["corpus-linux"]["native_archives"]["candidate"]
assert meta["red"]["native_archive_sha256"] == meta["corpus-linux"]["native_archives"]["reference"]
assert meta["green"]["native_archive_sha256"] == meta["corpus-linux"]["native_archives"]["candidate"]
for host,count in (("windows",2),("linux",1)):
    retired = json.loads((base/("retirement-"+host+".json")).read_text(encoding="utf-8"))
    assert retired["evidence_sha256"] == manifest["archive"]["sha256"]
    assert len(retired["directories"]) == count and all(d["removed"] for d in retired["directories"])
    assert sum(len(d["files"]) for d in retired["directories"]) == retired["removed_files"]
    assert sum(r["bytes"] for d in retired["directories"] for r in d["files"]) == retired["removed_bytes"]
    for directory in retired["directories"]:
        folder = Path(directory["folder"].replace("\\", "/")).name
        for row in directory["files"]:
            if row["kind"] == "exact-archived-evidence":
                entry = entries["unit/"+folder+"/"+row["file"]]
                assert (row["bytes"],row["sha256"]) == (entry["bytes"],entry["sha256"])
            else:
                assert row["kind"] == "reconstructible-client-or-dependency"
print("Verified region domain: four red boundary failures,36cases/OS,72native contracts,FFM,208Recastpairs,21benchmarks,29routes,strict4,memory5")
