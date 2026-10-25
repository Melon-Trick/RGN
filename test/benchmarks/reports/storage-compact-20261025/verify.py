"""Verify retained cleanup receipts, optionally every local decoded payload."""
from pathlib import Path, PurePosixPath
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
    records = summary["evidence"]["members"]
    assert sorted(proof.namelist()) == sorted(row["name"] for row in records)
    for record in records:
        data = proof.read(record["name"])
        assert len(data) == record["bytes"]
        assert hashlib.sha256(data).hexdigest() == record["sha256"]
    plan = json.loads(proof.read("plan.json"))
    assert hashlib.sha256(proof.read("repack.py")).hexdigest() == plan["owner_sha256"]
    assert len(summary["repacked"]) == len(plan["selected"]) == 8
    assert {row["source"].split("/")[-1] for row in summary["repacked"]} == set(plan["selected"])
    original = retained = decoded = count = 0
    for replacement in summary["repacked"]:
        data = proof.read(replacement["receipt"])
        row = json.loads(data)
        assert len(data) == replacement["receipt_bytes"]
        assert row["verified"] and row["removed"]
        for key, value in row.items():
            if key != "members":
                assert replacement[key] == value
        assert len(row["members"]) == replacement["member_count"]
        assert len({m["name"] for m in row["members"]}) == len(row["members"])
        assert sum(m["bytes"] for m in row["members"]) == row["decoded_bytes"]
        for member in row["members"]:
            name = PurePosixPath(member["name"])
            assert not name.is_absolute() and ".." not in name.parts
        original += row["source_bytes"]
        retained += row["archive_bytes"] + replacement["receipt_bytes"]
        decoded += row["decoded_bytes"]
        count += len(row["members"])
        if args.local:
            target = repo / "build" / row["archive"]
            assert target.stat().st_size == row["archive_bytes"]
            with target.open("rb") as stream:
                assert hashlib.file_digest(stream, "sha256").hexdigest() == row["archive_sha256"]
            with tarfile.open(target, "r|xz") as archive:
                for item, expected in zip(archive, row["members"], strict=True):
                    assert item.isfile() and item.name == expected["name"] and item.size == expected["bytes"]
                    with archive.extractfile(item) as stream:
                        assert hashlib.file_digest(stream, "sha256").hexdigest() == expected["sha256"]
            assert not (repo / "build" / row["source"]).exists()
    assert original == summary["original_bytes"]
    assert retained == summary["retained_bytes"]
    assert decoded == summary["decoded_bytes"] and count == summary["files"]
    assert original - retained == summary["net_removed_bytes"] > 0
assert summary["remaining"] == {"checked": 120, "open": 102, "closed_by_this_unit": 0}
print("Verified eight complete cleanup receipts" + (" and every local archive member" if args.local else ""))
