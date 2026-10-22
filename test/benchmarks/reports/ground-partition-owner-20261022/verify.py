from pathlib import Path
import argparse
import hashlib
import json
import re
import xml.etree.ElementTree as ET
import zipfile

parser = argparse.ArgumentParser()
parser.add_argument("--current", action="store_true")
args = parser.parse_args()
folder = Path(__file__).resolve().parent
proof = json.loads((folder / "qualification.json").read_text())
archive = folder / "evidence.zip"
assert proof["passed"] and hashlib.sha256(archive.read_bytes()).hexdigest() == proof["archive_sha256"]
with zipfile.ZipFile(archive) as z:
    assert set(z.namelist()) == {row["path"] for row in proof["files"]}
    for row in proof["files"]:
        assert hashlib.sha256(z.read(row["path"])).hexdigest() == row["sha256"], row["path"]

    def suite(label, count, failed=()):
        report = json.loads(z.read(label + "/regression.json"))
        assert report["passed"] == (not failed) and report.get("tests", len(report["selected_tests"])) == count
        tests = ET.fromstring(z.read(label + "/tests.xml")).findall("testcase")
        assert len(tests) == count
        assert {t.attrib["name"] for t in tests if t.find("failure") is not None} == set(failed)

    suite("linux", 26)
    suite("windows", 26, ("rgn.ground-corpus.undulating-links",))
    suite("isolated-windows", 1, ("rgn.ground-corpus.undulating-links",))
    suite("bindings-windows", 2)
    suite("guard-windows", 2)
    suite("guard-linux", 2)
    for label in ("linux", "bindings-windows"):
        java = z.read(label + "/java.log")
        assert b"RGN Java binding test suite passed" in java and b"verifyPublication" in java
    assert b"Acc" in z.read("blocked-bindings-windows/java.log")
    reference = json.loads(z.read("reference-corpus-windows/run.json"))
    assert not reference["passed"] and reference["timed_out"] and reference["timeout"] == 600
    for label in ("windows", "isolated-windows"):
        assert b"Timeout" in z.read(label + "/tests.log")
    for platform, size in (("windows", 984533), ("linux", 984304)):
        before = z.read("probe/" + platform + "/before/probe.log")
        after = z.read("probe/" + platform + "/after/probe.log")
        assert before == after and len(before) == size
        assert before.splitlines()[-1] == b"summary,3,2,2,192"
        for prefix, count in ((b"query,", 192), (b"refusal,", 12), (b"build,", 12), (b"phase,", 12)):
            assert len(re.findall(rb"^" + prefix, before, re.M)) == count
        for role in ("before", "after"):
            run = json.loads(z.read("probe/" + platform + "/" + role + "/qualification.json"))
            assert run["passed"] and run["stdout_sha256"] == hashlib.sha256(before).hexdigest()
    assert z.read("windows-producer-direct.log").startswith(b"partition_backend_contracts=6 unknown_registration=1")
    review = json.loads(z.read("review/qualification.json"))
    assert review["passed"] and len(review["stages"]) == 12
    assert all(s["exit_code"] == 0 for s in review["stages"])
    for label in ("enum-review", "fixture-review"):
        assert not json.loads(z.read("negative/" + label + "/qualification.json"))["passed"]
    equivalence = json.loads(z.read("source-equivalence.json"))
    assert equivalence["passed"] and len(equivalence["rows"]) == 4
    assert sum(row["tokens"] for row in equivalence["rows"]) == 3942
    memory = z.read("memory/memory.log")
    assert b"ERROR SUMMARY: 0 errors" in memory and b"suppressed: 0 from 0" in memory
    assert b"104,413 allocs, 104,413 frees" in memory and b"All heap blocks were freed" in memory
    if args.current:
        for source in proof["sources"]:
            assert (folder.parents[3] / source).read_bytes().replace(b"\r\n", b"\n") == z.read(
                "sources/" + source).replace(b"\r\n", b"\n"), source
print("Verified Ground ownership: three producers, 192 exact queries/OS, 24 typed refusals/OS, "
      "3942 preserved tokens, 12 Clang stages, Memcheck104413 freed; Linux26/26 and both FFM/publications. "
      "Windows long-corpus timing remains unqualified: candidate and original control time out at600s.")
