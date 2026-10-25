"""Verify archived Ground evidence; never convert a dated inconclusion into a pass."""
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
manifest = json.loads((base/"manifest.json").read_text(encoding="utf-8"))
digest = lambda data:hashlib.sha256(data).hexdigest()
canonical = lambda value:json.dumps(value,sort_keys=True,separators=(",",":")).encode()
assert manifest["qualified"] and not manifest["remaining"]["global_complete"]
archive_path = base/"evidence.zip"
assert digest(archive_path.read_bytes()) == manifest["archive"]["sha256"]
expected = {r["path"]:r for r in manifest["evidence"]}
assert len(expected) == manifest["archive"]["members"] == len(manifest["evidence"])
assert sum(r["bytes"] for r in expected.values()) == manifest["archive"]["decoded_bytes"]
meta = {}
kept = {}
source_hashes = {}
normalized = {}
csv_hashes = {}
corpus_prefixes = {
 "windows":"unit/requalified-corpus-windows/",
 "linux":"unit/rgn-ground-requalified-corpus-nge5y9pb/"
}
with zipfile.ZipFile(archive_path) as outer:
    assert outer.namelist() == ["payload.tar.xz"]
    with outer.open("payload.tar.xz") as stream:
        assert hashlib.file_digest(stream,"sha256").hexdigest() == manifest["archive"]["payload_sha256"]
    with outer.open("payload.tar.xz") as stream, tarfile.open(fileobj=stream,mode="r|xz") as archive:
        seen = set()
        for member in archive:
            assert member.isfile() and member.name in expected and member.name not in seen
            row = expected[member.name]
            data = archive.extractfile(member).read()
            assert len(data) == row["bytes"] == member.size and digest(data) == row["sha256"]
            seen.add(member.name)
            if member.name.startswith("00-meta/"):
                meta[Path(member.name).stem] = json.loads(data)
            elif member.name.startswith("source-final/"):
                relative = member.name[len("source-final/"):]
                source_hashes[relative] = digest(data)
                if args.check_source:
                    assert digest((repo/relative).read_bytes()) == row["sha256"],relative
            elif member.name.endswith(("tests.xml","java.log","memcheck.log","asan.log","routes-before.txt","routes-after.txt","reference.json","candidate.json")):
                kept[member.name] = data
            for host,prefix in corpus_prefixes.items():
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
                    rows = list(csv.DictReader(io.StringIO(data.decode("utf-8"))))
                    assert rows and all("query_ms" in r for r in rows)
                    for item in rows:
                        item.pop("query_ms")
                    csv_hashes[(host,name)] = digest(canonical(rows))
        assert seen == set(expected)

assert len(meta["reference"]["public_headers"]) == 193
assert len(meta["reference"]["configuration"]) == 3
for name,reference in meta["frozen-source"]["inputs"].items():
    assert source_hashes[name] == reference or name == "docs/frameworks.md",name
if args.check_source:
    for name,reference in {**meta["reference"]["public_headers"],**meta["reference"]["configuration"]}.items():
        assert digest((repo/name).read_bytes()) == reference,name

development = {
 "windows":"unit/requalified-windows/20261024-234411-3318fc17/",
 "linux":"unit/rgn-ground-reintegrated-e4lifopt/development/20261024-234413-0db5ae15/",
 "studio":"unit/studio-requalified-windows/20261024-235947-7ec8676d/"
}
for host,prefix in development.items():
    row = meta[host]
    count = 6 if host == "studio" else 36
    assert row["passed"] and row["tests"] == len(row["selected_tests"]) == count
    assert all(r["passed"] for r in row["stages"])
    junit = ET.fromstring(kept[prefix+"tests.xml"])
    cases = junit.findall(".//testcase")
    assert len(cases) == count and {x.attrib["name"] for x in cases} == set(row["selected_tests"])
    assert not any(c.find(tag) is not None for c in cases for tag in ("failure","error","skipped"))
    if host != "studio":
        text = kept[prefix+"java.log"].decode("utf-8")
        assert "Ground spatial raster FFM: 324 builds, 324 Engine publications, 648 route directions" in text
        assert "BUILD SUCCESSFUL" in text

pairs = csv_pairs = 0
for host in ("windows","linux"):
    row = meta["corpus-"+host]
    assert row["passed"] and row["pairs"] == 104 and not row["timing_qualification"]
    for review in row["review"]:
        assert len(review["normalized"]) == review["pairs"]
        for entry in review["normalized"]:
            assert normalized[(host,entry["reference"])] == normalized[(host,entry["candidate"])] == entry["sha256"]
            pairs += 1
        left = [name for h,name in csv_hashes if h == host and name.startswith(review["case"]+"-reference-capture")]
        assert len(left) == review["csv_pairs"]
        for name in left:
            other = name.replace("-reference-capture","-candidate-capture",1)
            assert csv_hashes[(host,name)] == csv_hashes[(host,other)]
            csv_pairs += 1
assert pairs == manifest["recast_pairs"] == 208 and csv_pairs == manifest["recast_csv_pairs"] == 24
assert len(normalized) == pairs*2 and len(csv_hashes) == csv_pairs*2

for row in meta["members"]["rows"]:
    before = {r["name"]:r["sha256"] for r in row["before"]}
    after = {r["name"]:r["sha256"] for r in row["after"]}
    assert len(before) == len(after) == 427 and set(before) == set(after)
    assert {n for n in before if before[n] != after[n]} == set(row["changed"])
    assert len(row["changed"]) == 4 and len(row["unchanged_query_members"]) == 28
    assert all(before[n] == after[n] for n in row["unchanged_query_members"])
assert meta["strict"]["passed"] and len(meta["strict"]["rows"]) == 7
assert all(row["exit"] == 0 for row in meta["strict"]["rows"])
assert meta["memory"]["passed"] and all(row["exit"] == 0 for row in meta["memory"]["rows"])
memory = kept["unit/rgn-ground-requalified-memory-u5wjvydd/memcheck.log"].decode()
for text in ("84,242 allocs, 84,242 frees","in use at exit: 0 bytes in 0 blocks","ERROR SUMMARY: 0 errors",
             "SUMMARY raw=0/432 normal=0/21 public=0/648","SUMMARY slopes=0/32"):
    assert text in memory,text
assert meta["tooling"]["exit"] == 0

original = meta["benchmarks-original"]
assert original["passed"] is False
assert original["failures"] == [{"name":"ground-scenarios","phase":"paired","verdict":"inconclusive"}]
assert len(original["rows"]) == 21 and sum(r["identical"] for r in original["rows"]) == 18
absolute = [s for s in original["stages"] if s["name"].startswith("absolute-")]
assert len(absolute) == 42 and all(s["passed"] for s in absolute)
for name in ("ground-navigation","ground-streaming"):
    assert original["benchmarks"][name]["timing"]["passed"]
assert original["streaming_query_timing"]["passed"]
assert original["streaming_query_timing"]["ceiling_ms"] == 320
assert not original["streaming_query_timing"]["ceiling_violations"]
assert original["benchmarks"]["ground-scenarios"]["timing"]["verdict"] == "inconclusive"
followup = meta["benchmark-followup"]
assert followup["passed"] and followup["benchmarks"]["ground-scenarios"]["timing"]["reference_control"]["passed"]
assert followup["policy"]["timing"] == {"rounds":8,"warmups":1,"maximum_regression_percent":10,"jitter_ms":5,"reference_controls":True}
assert followup["row"] == next(r for r in original["rows"] if r["name"] == "ground-scenarios")
for samples in followup["benchmarks"]["ground-scenarios"]["elapsed_ms"].values():
    assert len(samples) == 8
assert meta["routes"]["passed"] and meta["routes"]["route_cases"] == 29
route_prefix = "unit/rgn-ground-requalified-serialization-mdmnzsqj/"
assert kept[route_prefix+"routes-before.txt"] == kept[route_prefix+"routes-after.txt"]
assert digest(kept[route_prefix+"routes-before.txt"]) == meta["routes"]["sha256"]
print("Verified Ground integration:72 native contracts,6 Studio,208 JSON/24 CSV pairs,memory,29 routes;original CPU inconclusion retained,isolated follow-up passed")
