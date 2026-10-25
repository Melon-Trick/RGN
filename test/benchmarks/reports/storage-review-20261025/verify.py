"""Check cleanup receipts; optionally reread every locally retained TAR.XZ member."""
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
    entries = summary["evidence"]["members"]
    assert sorted(proof.namelist()) == sorted(row["name"] for row in entries)
    for row in entries:
        data = proof.read(row["name"])
        assert len(data) == row["bytes"]
        assert hashlib.sha256(data).hexdigest() == row["sha256"]
    decoded = original = retained = receipts = count = 0
    assert len(summary["repacked"]) == 4
    for replacement in summary["repacked"]:
        row = json.loads(proof.read(replacement["receipt"]))
        assert row["removed"] and row["verified"]
        assert len(row["members"]) == replacement["member_count"]
        assert len(set(item["name"] for item in row["members"])) == len(row["members"])
        assert sum(item["bytes"] for item in row["members"]) == row["decoded_bytes"]
        assert len(proof.read(replacement["receipt"])) == replacement["receipt_bytes"]
        for key, value in row.items():
            if key != "members":
                assert replacement[key] == value
        decoded += row["decoded_bytes"]
        original += row["source_bytes"]
        retained += row["archive_bytes"]
        receipts += replacement["receipt_bytes"]
        count += len(row["members"])
        if args.local:
            local = repo / "build" / row["archive"]
            with local.open("rb") as stream:
                assert hashlib.file_digest(stream, "sha256").hexdigest() == row["archive_sha256"]
            with tarfile.open(local, "r|xz") as archive:
                for member, item in zip(archive, row["members"], strict=True):
                    assert member.isfile() and member.name == item["name"] and member.size == item["bytes"]
                    with archive.extractfile(member) as stream:
                        assert hashlib.file_digest(stream, "sha256").hexdigest() == item["sha256"]
            assert not (repo / "build" / row["source"]).exists()
    assert decoded == summary["decoded_bytes"]
    assert count == summary["repacked_files"]
    assert original == summary["windows_original_zip_bytes"]
    assert retained == summary["windows_retained_archive_bytes"]
    assert receipts == summary["windows_retained_receipt_bytes"]
    assert original - retained - receipts == summary["windows_net_archive_reduction_bytes"] > 0
    linux = json.loads(proof.read("linux-retirement.json"))
    assert len(linux["directories"]) == summary["linux_removed_directories"] == 12
    assert all(row["removed"] for row in linux["directories"])
    rows = [row for directory in linux["directories"] for row in directory["files"]]
    assert len(rows) == summary["linux_removed_files"]
    assert sum(row["bytes"] for row in rows) == summary["linux_removed_bytes"]
    assert sum(row["kind"] == "exact-retained-mirror" for row in rows) == summary["linux_mirrored_files"]
    assert sum(row["kind"] == "reconstructible-elf" for row in rows) == summary["linux_reconstructible_elf_files"]
    assert len(json.loads(proof.read("pending-source.json"))) == summary["preserved_pending_inputs"] == 6
assert not summary["inventory"]["errors"]
assert summary["remaining"]["closed_by_this_unit"] == 0
print("Verified cleanup receipts" + (" and all local archive members" if args.local else ""))
