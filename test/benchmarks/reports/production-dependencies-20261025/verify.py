"""Verify the exact dependency-only change and its retained four evidence categories."""
from pathlib import Path
import argparse
import collections
import hashlib
import json
import re
import xml.etree.ElementTree as ET
import zipfile

parser = argparse.ArgumentParser()
parser.add_argument("--check-source", action="store_true")
parser.add_argument("--check-build", action="store_true")
args = parser.parse_args()
folder = Path(__file__).resolve().parent
root = folder.parents[3]
digest = lambda data: hashlib.sha256(data).hexdigest()
q = json.loads((folder / "qualification.json").read_text(encoding="utf-8"))
assert q["passed"] and len(q["categories"]) == 4
assert digest((folder / "evidence.zip").read_bytes()) == q["evidence_sha256"]
preparation_data = (folder / "verification-preparation.json").read_bytes()
assert digest(preparation_data) == q["verification_preparation_sha256"]
preparation = json.loads(preparation_data)
assert not preparation["first_verifier_passed"]
with zipfile.ZipFile(folder / "evidence.zip") as archive:
    manifest = json.loads(archive.read("manifest.json"))
    assert set(archive.namelist()) == set(manifest) | {"manifest.json"}
    for name, item in manifest.items():
        data = archive.read(name)
        assert len(data) == item["bytes"] and digest(data) == item["sha256"], name
    before = json.loads(archive.read("before.json"))
    fingerprints = json.loads(archive.read("before-fingerprints.json"))
    sources = json.loads(archive.read("source.json"))["inputs"]
    changes = json.loads(archive.read("changes.json"))["sources"]
    assert set(sources) == set(q["sources"]) == set(fingerprints) == set(before["sources"])
    assert len(sources) == len(changes) == q["strict_sources"] == 21
    bodies = lambda data: [line for line in data.decode().splitlines()
                           if line.strip() and not line.lstrip().startswith("#include ")]
    includes = lambda data: collections.Counter(re.findall(rb'^#include [<"]([^>"\n]+)[>"]', data, re.M))
    added = removed = 0
    normalized_sources = []
    for change in changes:
        name = change["source"]
        old = archive.read("sources/before/" + name)
        new = archive.read("sources/after/" + name)
        assert digest(old) == before["sources"][name] == fingerprints[name]
        assert q["changes_before_hash_encoding"] == "UTF-8 with CRLF normalized to LF"
        assert digest(old.replace(b"\r\n", b"\n")) == change["before_sha256"]
        if b"\r\n" in old:
            normalized_sources.append({"source": name, "raw_sha256": digest(old),
                                       "lf_normalized_sha256": change["before_sha256"],
                                       "crlf_lines": old.count(b"\r\n")})
        assert digest(new) == sources[name] == change["after_sha256"]
        assert bodies(old) == bodies(new), name
        observed_added = list((includes(new) - includes(old)).elements())
        observed_removed = list((includes(old) - includes(new)).elements())
        assert sorted(s.decode() for s in observed_added) == sorted(change["added"])
        assert sorted(s.decode() for s in observed_removed) == sorted(change["removed"])
        added += len(observed_added)
        removed += len(observed_removed)
        if args.check_source:
            assert (root / name).read_bytes().replace(b"\r\n", b"\n") == new.replace(b"\r\n", b"\n")
    assert added == q["added_includes"] == 11 and removed == q["removed_includes"] == 12
    assert normalized_sources == preparation["affected_sources"] and len(normalized_sources) == 4
    findings = json.loads(archive.read("before-findings.json"))
    assert {r["source"] for r in findings} == set(sources)
    assert sum(len(r["diagnostics"]) for r in findings) == q["before_diagnostics"] == 25
    for row in findings:
        raw = archive.read("before-logs/%04d.txt" % row["index"]).decode()
        assert all(d["message"] in raw for d in row["diagnostics"])
        assert all("misc-include-cleaner" in d["message"] for d in row["diagnostics"])
    strict = json.loads(archive.read("strict/qualification.json"))
    recipes = json.loads(archive.read("strict/compile_commands.json"))
    assert strict["passed"] and len(strict["rows"]) == len(recipes) == 21
    assert {r["file"] for r in strict["rows"]} == set(sources)
    for index, row in enumerate(strict["rows"]):
        assert row["exit"] == 0 and row["sha256"] == sources[row["file"]]
        assert not archive.read("strict/%d.log" % index)
        assert not any(a.startswith("-Wno-error=") for a in recipes[index]["arguments"])
    previous = root / "test/benchmarks/reports/native-static-inventory-20261025"
    previous_q = json.loads((previous / "qualification.json").read_text(encoding="utf-8"))
    assert digest((previous / "evidence.zip").read_bytes()) == previous_q["evidence_sha256"]
    with zipfile.ZipFile(previous / "evidence.zip") as old:
        config = archive.read("clang-tidy.yaml")
        assert config == old.read("config.yaml")
        old_findings = json.loads(old.read("findings.json"))["failed_files"]
        assert findings == [r for r in old_findings if r["source"] in sources]
        for row in findings:
            name = "logs/%04d.txt" % row["index"]
            assert archive.read("before-" + name) == old.read(name)
    after = json.loads(archive.read("after.json"))
    assert len(before["rows"]) == len(after) == 2
    count = 0
    for old, new in zip(before["rows"], after, strict=True):
        assert old["host"] == new["host"]
        assert old["sdk"] == new["sdk"]
        assert len(new["sdk"]["members"]) == q["sdk_members_per_os"] == 427
        assert len(old["objects"]) == len(new["objects"]) == 21
        assert {r["source"] for r in new["objects"]} == set(sources)
        for left, right in zip(old["objects"], new["objects"], strict=True):
            assert {k: v for k, v in left.items() if k != "retained"} == right
            member = next(m for m in new["sdk"]["members"] if m["name"] == Path(right["object"]).name)
            assert member["sha256"] == right["sha256"]
            count += 1
        if new["host"] == "linux":
            assert old["shared"] == new["shared"]
        else:
            assert len(new["shared"]) == 1 and old["shared"] != new["shared"]
            assert b"Linking CXX shared library" in archive.read("feedback/windows/build.log")
        if args.check_build:
            assert digest((root / new["sdk"]["path"]).read_bytes()) == new["sdk"]["sha256"]
            for item in new["objects"]:
                assert digest((root / item["object"]).read_bytes()) == item["sha256"]
            for item in new["shared"]:
                assert digest((root / item["path"]).read_bytes()) == item["sha256"]
    assert count == q["identical_affected_objects"] == 42
    guards = json.loads(archive.read("declarations.json"))
    assert len(guards["public_headers"]) == q["public_headers"] == 193
    assert len(guards["configuration"]) == q["configuration_files"] == 3
    if args.check_source:
        assert digest((root / ".clang-tidy").read_bytes()) == digest(config)
        for name, value in {**guards["public_headers"], **guards["configuration"]}.items():
            assert digest((root / name).read_bytes()) == value
    for host in ["windows", "linux"]:
        prefix = "feedback/" + host + "/"
        regression = json.loads(archive.read(prefix + "regression.json"))
        assert regression["passed"] and all(r["passed"] and r["exit_code"] == 0 for r in regression["stages"])
        tests = ET.fromstring(archive.read(prefix + "tests.xml"))
        assert int(tests.attrib["tests"]) == q["feedback"][host]["tests"] == 9
        assert int(tests.attrib["failures"]) == int(tests.attrib["skipped"]) == 0
        assert len(tests.findall("testcase")) == 9 and not tests.findall(".//failure")
        java = archive.read(prefix + "java.log")
        for marker in [b"> Task :nativeTest", b"> Task :verifyPublication", b"BUILD SUCCESSFUL",
                       b"RGN Java binding test suite passed"]:
            assert marker in java
    for name, value in q["retirement_receipts"].items():
        assert digest((folder / name).read_bytes()) == value
    retired = json.loads((folder / "retirement-windows.json").read_text(encoding="utf-8"))
    assert retired["removed"] and len(retired["files"]) == 160
    assert len({r["path"] for r in retired["files"]}) == 160
    assert sum(r["bytes"] for r in retired["files"]) == retired["bytes"] == 17468935
    saved_objects = {item["retained"]: item for row in before["rows"] for item in row["objects"]}
    assert sum(r["path"] in saved_objects for r in retired["files"]) == 42
    for item in retired["files"]:
        if item["path"] in saved_objects:
            expected = saved_objects[item["path"]]
            assert item["sha256"] == expected["sha256"] and item["bytes"] == expected["bytes"]
        else:
            prefix = "build/production-dependencies-20261025/receipt-input/"
            assert item["path"].startswith(prefix)
            payload = archive.read(item["path"].removeprefix(prefix))
            assert digest(payload) == item["sha256"] and len(payload) == item["bytes"]
    linux = json.loads((folder / "retirement-linux.json").read_text(encoding="utf-8"))
    assert len(linux["directories"]) == 2 and all(r["removed"] for r in linux["directories"])
    assert sum(f["bytes"] for d in linux["directories"] for f in d["files"]) == linux["bytes"] == 553133
assert q["remaining"] == {"checked": 120, "open": 102, "closed_by_this_unit": 0}
print("Verified four categories:21 sources/25 diagnostics,42 identical objects/two SDK archives,193+3 guards,18 contracts and FFM/publication.")
