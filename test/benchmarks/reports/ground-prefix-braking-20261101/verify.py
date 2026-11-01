"""Verify retained scope and evidence; do not rerun physics or claim global qualification."""
from pathlib import Path
import hashlib
import json
import lzma
import re
import tarfile

report = Path(__file__).resolve().parent
root = report.parents[3]
index = json.loads((report / "archive.json").read_text())
archive = report / index["archive"]
assert archive.stat().st_size == index["bytes"]
assert hashlib.sha256(archive.read_bytes()).hexdigest() == index["sha256"]

def blocks(raw):
    result = {}
    text = raw.decode().replace("\r\n", "\n")
    for block in re.split(r"(?m)(?=^\d+/\d+ Testing: )", text)[1:]:
        name = block.splitlines()[0].split("Testing: ", 1)[1]
        result[name] = block
    return result

references = []
with tarfile.open(archive, "r:xz") as stream:
    def read(name):
        if name not in index["files"]:
            return lzma.decompress(read(name + ".xz"))
        entry = index["files"][name]
        raw = stream.extractfile(entry["member"]).read()
        assert len(raw) == entry["bytes"]
        assert hashlib.sha256(raw).hexdigest() == entry["sha256"]
        return raw

    for name in index["files"]:
        read(name)
    for name in ["matrix-comparison.json", "historical-comparison.json", "format.json"]:
        assert read(name) == (report / name).read_bytes()
    assert read("rendered/prefix-braking.png") == (report / "prefix-braking.png").read_bytes()
    assert json.loads(read("rendered/source.json"))["frames_joined"] == 751
    for phase, platform in [("red", "windows"), ("red-collected", "linux")]:
        log = read(phase + "-" + platform + "/native.log").decode()
        assert "Test Failed." in log
        assert "forecast refusal selects a transient stop intent before fitting, never arrival" in log
    core = {"rgn.driven-motion", "rgn.driven-motion-api", "rgn.movement-controller",
            "rgn.lab-physics-branch", "rgn.lab-terminal-linear", "rgn.lab-terminal-natural"}
    for platform in ["windows", "linux"]:
        actual = blocks(read("final-" + platform + "/native.log"))
        assert len(actual) == 11
        assert all("Test Passed." in actual[name] for name in core)
        assert {name for name, block in actual.items() if "Test Failed." in block} == {
            "rgn.lab-ground-body-mass-drag"}
        unit = blocks(read("unit-final-" + platform + "/native.log"))
        assert set(unit) == {"rgn.driven-motion"}
        assert "Test Passed." in unit["rgn.driven-motion"]
        assert "driven_retained_prefix variants=48 categories=5" in unit["rgn.driven-motion"]
        log = read("final-" + platform + "/native.log").decode()
        results = [dict(word.split("=", 1) for word in line.split()[1:])
                   for line in log.splitlines() if line.startswith("ground_body_result ")]
        assert len(results) == 15 and sum(row["returning"] == "1" for row in results) == 14
        rows = json.loads(read("verified-journeys-" + platform + "/results.json"))
        assert len(rows) == 48
        for row in rows:
            assert row["returncode"] == 0 and row["metrics"]["returning"] == "1"
            log = read("verified-journeys-" + platform + "/" + row["case"] + ".log").decode()
            facts = next(line for line in log.splitlines() if line.startswith("ground_attempt_result "))
            assert dict(word.split("=", 1) for word in facts.split()[1:]) == row["metrics"]
            if "csv_reference" in row:
                references.append(row)
            else:
                raw = lzma.decompress(read("verified-journeys-" + platform + "/" + row["case"] + "/journey.csv.xz"))
                assert len(raw) == row["csv_bytes"]
                assert hashlib.sha256(raw).hexdigest() == row["csv_sha256"]
assert len(references) == 92

# One sequential pass per reference archive avoids N repeated decompressions.
# A expanded archive bytes, N references, L decoded CSV bytes: O(A+N+L) work,
# O(M+N) retained/auxiliary storage for M selected packed bytes. Only this bounded
# immutable corpus is assumed. Same byte/hash checks, no extracted files/writer;
# tar/lzma allocation/reclamation costs stay external. No CPU gain measured.
groups = {}
for row in references:
    ref = row["csv_reference"]
    groups.setdefault(ref["report"], set()).add(ref["member"])
members = {}
for name, wanted in groups.items():
    folder = root / name
    other = json.loads((folder / "archive.json").read_text())
    file = folder / other["archive"]
    assert hashlib.sha256(file.read_bytes()).hexdigest() == other["sha256"]
    with tarfile.open(file, "r:xz") as stream:
        for member in stream:
            if member.name in wanted:
                members[name, member.name] = stream.extractfile(member).read()
for row in references:
    ref = row["csv_reference"]
    packed = members[ref["report"], ref["member"]]
    assert hashlib.sha256(packed).hexdigest() == ref["packed_sha256"]
    raw = lzma.decompress(packed)
    assert len(raw) == row["csv_bytes"]
    assert hashlib.sha256(raw).hexdigest() == row["csv_sha256"]
print("Verified scoped red/green, six direct contracts per OS,14/15 bodies per OS and96 completed historical journeys; remaining mass refusal preserved.")
