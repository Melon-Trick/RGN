"""Verify the four native clarity changes and five retained evidence categories."""
from pathlib import Path
import argparse
import copy
import csv
import hashlib
import io
import json
import lzma
import re
import sys
import tarfile
import xml.etree.ElementTree as ET

parser = argparse.ArgumentParser()
parser.add_argument("--check-source", action="store_true")
parser.add_argument("--check-build", action="store_true")
args = parser.parse_args()
folder = Path(__file__).resolve().parent
root = folder.parents[3]
digest = lambda data: hashlib.sha256(data).hexdigest()
q = json.loads((folder / "qualification.json").read_text(encoding="utf-8"))
assert len(q["categories"]) == 5
assert digest((folder / q["evidence_file"]).read_bytes()) == q["evidence_sha256"]
conversion_bytes = (folder / q["lossless_conversion_receipt"]).read_bytes()
assert digest(conversion_bytes) == q["lossless_conversion_receipt_sha256"]
conversion = json.loads(conversion_bytes)
assert conversion["verified"] and conversion["removed"]
assert conversion["source_sha256"] == q["original_zip_sha256"]
assert conversion["archive_sha256"] == q["evidence_sha256"]
# Historical proof validation only: random-access parity needs O(T) cached bytes
# for T decoded report bytes, plus one JSON pair. No files or SDK are extracted.
payload = {}
with tarfile.open(folder / q["evidence_file"], "r|xz") as archive:
    for member, expected in zip(archive, conversion["members"], strict=True):
        assert member.isfile() and member.name == expected["name"] and member.size == expected["bytes"]
        data = archive.extractfile(member).read()
        assert digest(data) == expected["sha256"] and member.name not in payload
        payload[member.name] = data
manifest = json.loads(payload["manifest.json"])
assert set(payload) == set(manifest) | {"manifest.json"}
for name, item in manifest.items():
    assert len(payload[name]) == item["bytes"] and digest(payload[name]) == item["sha256"]
before = json.loads(payload["before.json"])
sources = json.loads(payload["source.json"])["inputs"]
assert sources == q["sources"] and len(sources) == 4
for name, value in sources.items():
    old = payload["sources/before/" + name]
    new = payload["sources/after/" + name]
    assert digest(old) == before["sources"][name] and digest(new) == value
    a = old.replace(b"\r\n",b"\n").decode()
    b = new.replace(b"\r\n",b"\n").decode()
    if name.endswith("ground_builder_filters.cpp"):
        a = a.replace('#include "ground_builder_assertions.h"\n\n#include <stdlib.h>',
                      '#include "ground_builder_assertions.h"\n#include "ground_builder_rasterization_contract.h"')
        assert a.count("NULL") == 3 + a.count("RGN_GROUND_BUILD_NULL_AREA")
        a = re.sub(r"\bNULL\b", "nullptr", a)
        old_branch = '''\t\t\t\tif (lowestNeighborFloorDifference < -walkableClimb)
\t\t\t\t{
\t\t\t\t\tspan->area = RGN_GROUND_BUILD_NULL_AREA;
\t\t\t\t}
\t\t\t\t// If the difference between all neighbor floors is too large, this is a steep slope, so mark the span as an unwalkable ledge.
\t\t\t\telse if (highestTraversableNeighborFloor - lowestTraversableNeighborFloor > walkableClimb)'''
        new_branch = '''\t\t\t\t// If the difference between all neighbor floors is too large, this is a steep slope, so mark the span as an unwalkable ledge.
\t\t\t\tif (lowestNeighborFloorDifference < -walkableClimb
\t\t\t\t\t|| highestTraversableNeighborFloor - lowestTraversableNeighborFloor > walkableClimb)'''
        assert a.count(old_branch) == 1
        a = a.replace(old_branch, new_branch)
    elif name.endswith("ground_builder_mesh_vertex_removal.cpp"):
        a = a.replace("                if (bestMergeVal > 0)", "\t\t\tif (bestMergeVal > 0)")
    elif name.endswith("ground_query_polygons.cpp"):
        a = a.replace("\nclass rgnGroundQueryCollectPolysQuery final", "\nnamespace {\nclass rgnGroundQueryCollectPolysQuery final", 1)
        a = a.replace("\n};\n\n/// @par", "\n};\n} // namespace\n\n/// @par", 1)
    else:
        a = a.replace("    for (std::size_t index = 0; index < portals.size(); ++index) {\n        const NavigationPortal& portal = portals[index];",
                      "    for (const NavigationPortal& portal : portals) {")
    assert a == b, name
    if args.check_source:
        assert (root / name).read_bytes().replace(b"\r\n",b"\n") == new.replace(b"\r\n",b"\n")
findings = json.loads(payload["original-findings.json"])
assert {r["source"] for r in findings} == set(sources)
assert sum(len(r["diagnostics"]) for r in findings) == q["original_diagnostics"] == 8
for row in findings:
    raw = payload["original-logs/%04d.txt" % row["index"]].decode()
    assert all(d["message"] in raw for d in row["diagnostics"])
run = lambda key: "runs/" + q["run_paths"][key]
review = json.loads(payload[run("strict")])
assert review["passed"] and len(review["rows"]) == q["strict_sources"] == 4
for index, row in enumerate(review["rows"]):
    assert row["exit"] == 0 and row["sha256"] == sources[row["file"]]
    assert not payload[str(Path(run("strict")).parent / (str(index) + ".log")).replace("\\","/")]
after = json.loads(payload["after-native.json"])
expected_members = {"ground_builder_filters.cpp", "ground_query_polygons.cpp", "navigation_connectivity_graph.cpp"}
for old, current in zip(before["rows"], after, strict=True):
    assert old["host"] == current["host"]
    old_members = {r["name"]:r for r in old["sdk"]["members"]}
    new_members = {r["name"]:r for r in current["sdk"]["members"]}
    assert len(new_members) == len(old_members) == q["sdk_members_per_os"] == 427
    changed = {name for name in old_members if old_members[name] != new_members[name]}
    assert changed == set(current["changed_members"])
    assert {name.removesuffix(".o").removesuffix(".obj") for name in changed} == expected_members
    assert len(changed) == q["changed_members_per_os"] == 3
    assert len(new_members) - len(changed) == q["unchanged_members_per_os"] == 424
    if args.check_build:
        assert digest((root / current["sdk"]["path"]).read_bytes()) == current["sdk"]["sha256"]
        for item in current["shared"]:
            assert digest((root / item["path"]).read_bytes()) == item["sha256"]
guards = before["guards"]
assert len(guards["public_headers"]) == q["public_headers"] == 193
assert len(guards["configuration"]) == q["configuration_files"] == 3
if args.check_source:
    for name, value in {**guards["public_headers"], **guards["configuration"]}.items():
        assert digest((root / name).read_bytes()) == value
    assert (root / ".clang-tidy").read_bytes().replace(b"\r\n",b"\n") == payload["clang-tidy.yaml"].replace(b"\r\n",b"\n")
for host in ["windows", "linux"]:
    prefix = "runs/windows/" if host == "windows" else "runs/" + q["feedback"][host]["folder"] + "/"
    report = json.loads(payload[prefix + "regression.json"])
    assert report["passed"] and all(r["passed"] and r["exit_code"] == 0 for r in report["stages"])
    tests = ET.fromstring(payload[prefix + "tests.xml"])
    assert int(tests.attrib["tests"]) == q["feedback"][host]["tests"] == 50
    assert int(tests.attrib["failures"]) == int(tests.attrib["skipped"]) == 0
    for marker in [b"> Task :nativeTest", b"> Task :verifyPublication", b"BUILD SUCCESSFUL", b"RGN Java binding test suite passed"]:
        assert marker in payload[prefix + "java.log"]
corpus = json.loads(payload[run("corpus")])
assert corpus["passed"] and all(r["exit"] == 0 for r in corpus["rows"])
prefix = str(Path(run("corpus")).parent).replace("\\","/") + "/"
json_count = csv_count = 0
for case in corpus["review"]:
    mapping = {int(k):v for k,v in case["source_identity_bijection"].items()}
    assert len(set(mapping.values())) == len(mapping)
    for pair in case["normalized"]:
        a = json.loads(payload[prefix + pair["reference"]])
        b = json.loads(payload[prefix + pair["candidate"]])
        for value in [a,b]:
            assert set(value.pop("timings_ms")) == {"reference_build","reference_query","stream_build","stream_query"}
        for role in ["reference", "streamed"]:
            for cell in a[role]["corridor"]:
                assert bool(cell["source"]) == bool(mapping[cell["source"]])
                cell["source"] = mapping[cell["source"]]
        left = json.dumps(a,sort_keys=True,separators=(",",":"))
        assert left == json.dumps(b,sort_keys=True,separators=(",",":"))
        assert digest(left.encode()) == pair["sha256"]
        json_count += 1
    csv_names = [name.removeprefix(prefix) for name in payload
                 if name.startswith(prefix + case["case"] + "-reference-capture") and name.endswith(".csv")]
    assert len(csv_names) == case["csv_pairs"]
    for name in csv_names:
        other = name.replace("-reference-capture", "-candidate-capture", 1)
        values = []
        for item in [name,other]:
            rows = list(csv.DictReader(io.StringIO(payload[prefix + item].decode())))
            assert rows
            for row in rows: row.pop("query_ms")
            values.append(rows)
        assert values[0] == values[1]
        csv_count += 1
assert json_count == corpus["pairs"] == q["recast_json_pairs"] == 104
assert csv_count == q["recast_csv_pairs"] == 12
routes = json.loads(payload[run("routes")])
prefix = str(Path(run("routes")).parent).replace("\\","/") + "/"
assert routes["passed"] and routes["route_data_equal"]
route_data = payload[prefix + "routes-before.txt"]
assert route_data == payload[prefix + "routes-after.txt"] and digest(route_data) == routes["sha256"]
assert sum(line.startswith(b"case ") for line in route_data.splitlines()) == q["route_cases"] == 29
memory = json.loads(payload[run("memory")])
assert memory["passed"] and all(r["exit"] == 0 for r in memory["rows"])
prefix = str(Path(run("memory")).parent).replace("\\","/") + "/"
allocations = 0
for name in ["rgn.ground","rgn.incremental-topology"]:
    assert next(r for r in memory["rows"] if r["name"] == "asan-" + name)["exit"] == 0
    raw = payload[prefix + "memcheck-" + name + ".log"].decode()
    assert "ERROR SUMMARY: 0 errors" in raw and "in use at exit: 0 bytes in 0 blocks" in raw
    a,b = re.search(r"([\d,]+) allocs, ([\d,]+) frees",raw).groups()
    assert a == b
    allocations += int(a.replace(",",""))
assert allocations == q["memcheck_allocations_and_frees"] == 171850
policy_data = (folder / "benchmark-policy.json").read_bytes()
assert digest(policy_data) == q["benchmark_policy_sha256"]
policy = json.loads(policy_data)
sys.path.insert(0,str(root / "tools/test"))
from regression.core import compare_metrics, parse_metrics
from regression.timing import assess, assess_metric
bench = json.loads(payload[run("benchmarks")])
assert bench["passed"] and not bench["failures"] and not bench["protected_workload_delta"]
assert len(bench["rows"]) == q["benchmarks"] == 21
assert sum(r["identical"] for r in bench["rows"]) == q["identical_benchmark_entries"] == 8
assert len(bench["benchmarks"]) == q["paired_benchmark_entries"] == 13
assert all(s["exit_code"] == 0 for s in bench["stages"])
prefix = str(Path(run("benchmarks")).parent).replace("\\","/") + "/"
for name, entry in bench["benchmarks"].items():
    for index, sample in enumerate(entry["warmups"],1):
        for role in ["reference","candidate"]:
            assert parse_metrics(payload[prefix + f"warmup-{name}-{index}-{role}.log"].decode(),policy["metrics"]) == sample[role]
        compare_metrics(sample["reference"],sample["candidate"],policy["metrics"])
    for index in range(policy["timing"]["rounds"]):
        samples = {role:entry["samples"][role][index] for role in ["reference","candidate","reference_control"]}
        for role, sample in samples.items():
            assert parse_metrics(payload[prefix + f"metrics-{name}-{index+1}-{role}.log"].decode(),policy["metrics"]) == sample
        for first,second in [("reference","candidate"),("reference","reference_control"),("reference_control","reference")]:
            compare_metrics(samples[first],samples[second],policy["metrics"])
    timing = assess(entry["elapsed_ms"]["reference"],entry["elapsed_ms"]["candidate"],policy["timing"],entry["elapsed_ms"]["reference_control"])
    assert timing == entry["timing"] and timing["passed"] and timing["verdict"] == "passed"
assert assess_metric(bench["benchmarks"]["ground-streaming"],"query_total_ms",policy["timing"],320.0) == q["streaming_query_timing"]
assert digest((folder / q["visual"]["file"]).read_bytes()) == q["visual"]["sha256"]
assert q["visual"]["source"] in payload
assert q["remaining"]["checked"] == 120 and q["remaining"]["open"] == 102
assert q["remaining"]["baseline_fixtures_to_requalify"] == 39 and q["remaining"]["closed_by_this_unit"] == 0
old_objects = {r['retained'].split('native-production-clarity-20261025/',1)[1]:r
               for host in before['rows'] for r in host['objects']}
old_linux_sdk = next(host['sdk'] for host in before['rows'] if host['host'] == 'linux')
known_generated = {}
corpus = json.loads(payload[run('corpus')])
corpus_base = '/tmp/' + Path(run('corpus')).parts[1]
known_generated[corpus_base + '/client.o'] = corpus['client_object_sha256']
known_generated.update({v['path']:v['sha256'] for v in corpus['executables'].values()})
for row in bench['rows']:
    for item in row['clients'] + list(row['linked'].values()):
        known_generated[item.get('path',item.get('object'))] = item['sha256']
for host, entry in q['retirement'].items():
    data = (folder / entry['file']).read_bytes()
    assert digest(data) == entry['sha256']
    raw = lzma.decompress(data)
    assert digest(raw) == entry['decoded_sha256']
    receipt = json.loads(raw)
    assert receipt['removed'] and receipt['bytes'] == entry['bytes'] == sum(r['bytes'] for r in receipt['files'])
    assert len(receipt['files']) == entry['files']
    assert len({r['path'] for r in receipt['files']}) == entry['files']
    new_hashes = 0
    for row in receipt['files']:
        if 'archive_member' in row:
            archived = payload[row['archive_member']]
            assert digest(archived) == row['sha256'] and len(archived) == row['bytes']
        elif host == 'windows':
            expected = old_linux_sdk if row['path'] == 'reference/linux/librgn_native.a' else old_objects[row['path']]
            assert row['sha256'] == expected['sha256'] and row['bytes'] == expected['bytes']
        elif row['path'] in known_generated:
            assert row['sha256'] == known_generated[row['path']]
        else:
            # These seven reconstructible outputs have successful archived commands,
            # but their digest was first recorded at retirement, not before testing.
            assert 'digest recorded at retirement' in row['basis']
            memory = json.loads(payload[run('memory')])
            outputs = {r['command'][r['command'].index('-o')+1]
                       for r in memory['rows'] if r['exit'] == 0 and '-o' in r['command']}
            routes_base = '/tmp/' + Path(run('routes')).parts[1]
            outputs |= {routes_base + '/route-probe-' + side for side in ('before','after')}
            assert row['path'] in outputs
            new_hashes += 1
        if host == 'windows':
            local = root / 'build/native-production-clarity-20261025' / row['path']
            assert not Path(row['path']).is_absolute() and '..' not in Path(row['path']).parts
            assert not local.exists()
        else:
            assert any(row['path'].startswith(base + '/') for base in receipt['roots'])
    assert new_hashes == (7 if host == 'linux' else 0)
assert digest((folder / 'storage-after.json').read_bytes()) == q['storage_after_sha256']
print("Verified five categories:4sources/8diagnostics,100contracts+FFM,104JSON/12CSVpairs,29routes,ASan/Memcheck,21benchmarks with13paired passes;39baseline fixtures remain.")
