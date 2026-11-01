"""Verify fixture-boundary evidence without rebuilding or rerunning physics."""
from pathlib import Path
import hashlib
import json
import lzma
import tarfile

report = Path(__file__).resolve().parent
root = report.parents[3]
index = json.loads((report / "archive.json").read_text())
archive = report / index["archive"]
assert archive.stat().st_size == index["bytes"]
assert hashlib.sha256(archive.read_bytes()).hexdigest() == index["sha256"]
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
    assert read("comparison.json") == (report / "comparison.json").read_bytes()
    for name in ["review-final/results.json", "review-branch/results.json"]:
        rows = json.loads(read(name))
        assert len(rows) == 4 and all(row["returncode"] == 0 for row in rows)
    all_rows = []
    for platform in ["windows", "linux"]:
        rows = json.loads(read("verified-journeys-" + platform + "/results.json"))
        assert len(rows) == 48
        all_rows.extend(rows)

# Scan each immutable reference archive once, rather than decompressing it per
# CSV. For A total expanded archive bytes, N references and L expanded CSV bytes:
# O(A+N+L) reads/hash/decompression work, O(M+N) retained/auxiliary memory, where M
# is the selected packed-member bytes. No disk extraction or extra writer. This
# assumes the verified immutable archives fit this report's bounded corpus;
# tar/lzma allocator and reclamation costs remain external. Same per-file hashes
# and byte lengths are checked. No measured CPU improvement is claimed.
groups = {}
for row in all_rows:
    ref = row["csv_reference"]
    groups.setdefault(ref["report"], set()).add(ref["member"])
members = {}
for name, required in groups.items():
    folder = root / name
    other = json.loads((folder / "archive.json").read_text())
    path = folder / other["archive"]
    assert hashlib.sha256(path.read_bytes()).hexdigest() == other["sha256"]
    with tarfile.open(path, "r:xz") as previous:
        for member in previous:
            if member.name in required:
                members[name, member.name] = previous.extractfile(member).read()
for row in all_rows:
    ref = row["csv_reference"]
    packed = members[ref["report"], ref["member"]]
    assert hashlib.sha256(packed).hexdigest() == ref["packed_sha256"]
    raw = lzma.decompress(packed)
    assert len(raw) == row["csv_bytes"]
    assert hashlib.sha256(raw).hexdigest() == row["csv_sha256"]
    assert row["metrics"]["returning"] == "1"
print("Verified fixture contracts, eight reviews, exact comparisons and96 canonical native CSVs.")
