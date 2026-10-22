from pathlib import Path
import argparse
import hashlib
import json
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

    def suite(label, count):
        report = json.loads(z.read(label + "/regression.json"))
        assert report["passed"] and all(s["passed"] for s in report["stages"])
        tests = ET.fromstring(z.read(label + "/tests.xml")).findall("testcase")
        assert len(tests) == count and all(t.find("failure") is None for t in tests)
        return report

    for host, size in (("windows", 1916077), ("linux", 1887231)):
        suite("baseline/" + host, 7)
        suite("owner-before/" + host, 1)
        report = suite(host, 50)
        java = z.read(host + "/java.log")
        assert b"RGN Java binding test suite passed" in java and b"verifyPublication" in java
        if host == "windows":
            assert "rgn.editor" in report["selection"]["targets"]
        before = z.read("probe/" + host + "/before/probe.log")
        after = z.read("probe/" + host + "/after/probe.log")
        assert before == after and len(before) == size
        assert before.splitlines()[-1] == b"summary,1800,1737,42,21,15633"
        for role in ("before", "after"):
            run = json.loads(z.read("probe/" + host + "/" + role + "/qualification.json"))
            assert run["passed"] and run["stdout_sha256"] == hashlib.sha256(before).hexdigest()
        assert z.read("csv/" + host + "/before.csv") == z.read("csv/" + host + "/after.csv")
        assert len(z.read("csv/" + host + "/after.csv").splitlines()) == 259  # Header plus 258 samples.

    review = json.loads(z.read("review/qualification.json"))
    assert review["passed"] and len(review["stages"]) == 12
    assert all(s["exit_code"] == 0 for s in review["stages"])
    cognitive = [s for s in review["stages"] if s["name"].startswith("cognitive-")]
    assert len(cognitive) == 4 and all(
        "--warnings-as-errors=readability-function-cognitive-complexity" in s["command"]
        for s in cognitive
    )
    for label in ("initial-review", "owner-review"):
        assert not json.loads(z.read("negative/" + label + "/qualification.json"))["passed"]
    equivalence = json.loads(z.read("source-equivalence.json"))
    assert equivalence["passed"] and len(equivalence["rows"]) == 18
    assert sum(row["tokens"] for row in equivalence["rows"]) == 8012
    assert equivalence["rows"][-1]["tokens"] == 3553

    for label, allocations in (("memory", b"62,633"), ("life-memory", b"5,326")):
        logs = [z.read(name) for name in z.namelist() if name.startswith(label + "/") and name.endswith(".log")]
        combined = b"\n".join(logs)
        assert b"ERROR SUMMARY: 0 errors" in combined and b"suppressed: 0 from 0" in combined
        assert allocations + b" allocs, " + allocations + b" frees" in combined
        assert b"All heap blocks were freed" in combined
    assert any(b"fitting_owner_lifetimes=3" in z.read(name) for name in z.namelist()
               if name.startswith("life-memory/") and name.endswith(".log"))
    profile = json.loads(z.read("profile/qualification.json"))
    assert profile["passed"] and [r["total_instructions"] for r in profile["runs"]] == [535824066, 535986188]
    analysis = json.loads(z.read("profile/analysis.json"))
    assert analysis["passed"] and [r["inclusive_build_instructions"] for r in analysis["rows"]] == [365986040, 366148148]
    assert z.read("profile/before.stdout.log") == z.read("profile/after.stdout.log")
    assert z.read("profile/after.stdout.log") == z.read("probe/linux/after/probe.log")
    assert (folder / "fitting.png").read_bytes() == z.read("figure/fitting.png")
    if args.current:
        for source in proof["sources"]:
            assert (folder.parents[3] / source).read_bytes().replace(b"\r\n", b"\n") == z.read(
                "sources/" + source).replace(b"\r\n", b"\n"), source
print("Verified fitting owners: 1800 exact receipts/OS, three lifetime cases before/after, "
      "50/50 contracts and FFM/publication per OS, 8012 retained tokens, 12 strict Clang stages; "
      "Memcheck62633+5326 freed. Profile records a small instruction overhead, not a speed gain.")
