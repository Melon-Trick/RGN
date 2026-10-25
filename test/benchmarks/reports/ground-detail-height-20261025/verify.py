"""Verify safe height-sampling evidence, original refusals and bounded sparse lookup."""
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
prefixes = {"windows":"unit/corpus-windows/","linux":"unit/rgn-height-corpus-izmfog_k/"}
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
            elif member.name.endswith(("tests.xml", ".log", ".callgrind", ".csv", ".java", ".cpp", "routes-before.txt", "routes-after.txt")):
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
 "windows":"unit/windows/20261025-013833-ab6af0d3/",
 "linux":"unit/rgn-height-development-8xnflzl0/development/20261025-013834-349bee1b/",
 "refresh-windows":"unit/refresh-windows/20261025-014328-78bc7f86/",
 "refresh-linux":"unit/rgn-height-refresh-bmzf7ugb/development/20261025-014329-4648ab61/",
 "studio":"unit/studio-windows/20261025-014912-b60180fb/"
}
for name,prefix in development.items():
    row = meta[name]
    expected_count = 36 if name in ("windows","linux") else 6 if name == "studio" else 1
    assert row["tests"] == len(row["selected_tests"]) == expected_count
    cases = ET.fromstring(kept[prefix+"tests.xml"]).findall(".//testcase")
    assert len(cases) == expected_count and {r.attrib["name"] for r in cases} == set(row["selected_tests"])
    assert not any(r.find(tag) is not None for r in cases for tag in ("failure","error","skipped"))
    assert all(r["passed"] for r in row["stages"] if r["name"] != "java")
    assert row["passed"] and all(r["passed"] for r in row["stages"])
for host in ("windows","linux"):
    text = kept[development["refresh-"+host]+"java.log"].decode("utf-8")
    assert text.count("Ground height sampling FFM: 30 builds and Engine publications") == 1
    assert "BUILD SUCCESSFUL" in text and "RGN Java binding test suite passed" in text
suite = kept["source-final/bindings/java/src/test/java/fr/vriege/rgn/JavaBindingTestSuite.java"].decode()
for fixture in ("JavaGroundDetailSamplingTest", "JavaGroundDetailEdgeCountTest", "JavaGroundHeightSamplingTest"):
    assert suite.count(fixture+".run();") == 1
red_prefix = "unit/rgn-detail-height-diagnosis-mnzl4qz0/"
green_prefix = "unit/rgn-detail-height-diagnosis-65n95fit/"
for case in ("1e-40-1-6", "1.40129846e-45-1-6"):
    red = kept[red_prefix+"public-"+case+".log"].decode()
    green = kept[green_prefix+"public-"+case+".log"].decode()
    assert "runtime error:" in red and "outside the range" in red
    assert "runtime error:" not in green and "status=0 polygons=1" in green
for prefix in (red_prefix,green_prefix):
    refusal = kept[prefix+"public-1e-40-1e-40-6.log"].decode()
    assert "status=2" in refusal and "runtime error:" not in refusal
assert meta["strict"]["passed"] and len(meta["strict"]["rows"]) == 4
assert all(r["exit"] == 0 for r in meta["strict"]["rows"])
assert meta["memory"]["passed"] and all(r["exit"] == 0 for r in meta["memory"]["rows"])
memory = kept["unit/rgn-height-memory-gj0xs257/memcheck.log"].decode()
for text in ("6,319 allocs, 6,319 frees","in use at exit: 0 bytes in 0 blocks","ERROR SUMMARY: 0 errors",
             "height sampling: 71280 legacy comparisons","anisotropic height sampling: 30 builds, 12 vertical refusals"):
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
    assert {n for n in a if a[n] != b[n]} == set(row["changed"]) and len(row["changed"]) == 2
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
prefix = "unit/rgn-height-serialization-t5bnm0qk/"
assert kept[prefix+"routes-before.txt"] == kept[prefix+"routes-after.txt"]
assert digest(kept[prefix+"routes-before.txt"]) == meta["routes"]["sha256"]
table = list(csv.DictReader(io.StringIO(kept["unit/public-comparison.csv"].decode())))
assert len(table) == 7
profile = meta["profile"]
for row in profile["rows"]:
    prefix = "unit/rgn-height-profile-zxupob5p/"+row["role"]
    raw = kept[prefix+".callgrind"]
    assert digest(raw) == row["profile_sha256"]
    totals = next(int(line.split()[1]) for line in raw.decode().splitlines() if line.startswith("totals:"))
    text = kept[prefix+".log"].decode()
    assert "Collected :" in text and str(totals) in text
    assert "checksum=524280" in text
    assert totals == row["Ir"] == row["collected_Ir"]
assert [row["Ir"] for row in profile["rows"]] == [23196063,4283]
for name in ("public-comparison.png","kernel-profile.png"):
    assert digest((base/name).read_bytes()) == entries["visual/"+name]["sha256"]
retired = json.loads((base/"retirement-windows.json").read_text(encoding="utf-8"))
assert retired["evidence_sha256"] == manifest["archive"]["sha256"]
assert len(retired["directories"]) == 2 and all(d["removed"] for d in retired["directories"])
assert sum(r["bytes"] for d in retired["directories"] for r in d["files"]) == retired["removed_bytes"]
for directory in retired["directories"]:
    folder = Path(directory["folder"].replace("\\", "/")).name
    for row in directory["files"]:
        if row["kind"] == "exact-archived-evidence":
            entry = entries["unit/"+folder+"/"+row["file"]]
            assert (row["bytes"],row["sha256"]) == (entry["bytes"],entry["sha256"])
        else:
            assert row["kind"] == "reconstructible-client-or-dependency"
print("Verified height sampling: numerical red/green/refusal,72+2 native contracts,final FFM,208 Recast pairs,21 benchmarks,29 routes,memory,sparse kernel profiles")
