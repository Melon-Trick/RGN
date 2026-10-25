"""Verify retained cleanup receipts; --local additionally reads the two TAR.XZ files."""
from pathlib import Path
import argparse
import hashlib
import json
import tarfile
import zipfile

parser = argparse.ArgumentParser()
parser.add_argument("--local", action="store_true")
args = parser.parse_args()
base = Path(__file__).resolve().parent
repo = base.parents[3]
summary = json.loads((base / "summary.json").read_text(encoding="utf-8"))
payload = base / "evidence.zip"
assert hashlib.sha256(payload.read_bytes()).hexdigest() == summary["evidence"]["sha256"]
with zipfile.ZipFile(payload) as proof:
    expected = summary["evidence"]["members"]
    assert sorted(proof.namelist()) == sorted(x["name"] for x in expected)
    for row in expected:
        data = proof.read(row["name"])
        assert len(data) == row["bytes"] and hashlib.sha256(data).hexdigest() == row["sha256"]
    for replacement in summary["repacked"]:
        row = json.loads(proof.read(replacement["receipt"]))
        assert row["removed"] and row["verified"]
        assert len(row["members"]) == replacement["member_count"]
        assert len(set(x["name"] for x in row["members"])) == len(row["members"])
        assert sum(x["bytes"] for x in row["members"]) == row["decoded_bytes"]
        if args.local:
            local = repo / "build" / row["archive"]
            with local.open("rb") as stream:
                assert hashlib.file_digest(stream,"sha256").hexdigest() == row["archive_sha256"]
            with tarfile.open(local,"r|xz") as archive:
                for member, item in zip(archive,row["members"],strict=True):
                    assert member.isfile() and member.name == item["name"] and member.size == item["bytes"]
                    with archive.extractfile(member) as stream:
                        assert hashlib.file_digest(stream,"sha256").hexdigest() == item["sha256"]
            assert not (repo / "build" / row["source"]).exists()
    linux = json.loads(proof.read("linux-retirement.json"))
    assert len(linux["directories"]) == summary["linux_removed_directories"] == 8
    assert all(d["removed"] for d in linux["directories"])
    assert sum(len(d["files"]) for d in linux["directories"]) == summary["linux_removed_files"]
    assert sum(r["bytes"] for d in linux["directories"] for r in d["files"]) == summary["linux_removed_bytes"]
assert not summary["inventory"]["errors"]
assert summary["remaining"]["closed_by_this_unit"] == 0
print("Verified lossless storage receipts" + (" and every local TAR.XZ member" if args.local else ""))
