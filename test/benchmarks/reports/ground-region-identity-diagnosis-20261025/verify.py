"""Verify the retained red region-domain diagnosis, without declaring qualification."""
from pathlib import Path
import hashlib
import json
import zipfile

base = Path(__file__).resolve().parent
summary = json.loads((base / "summary.json").read_text(encoding="utf-8"))
payload = base / "evidence.zip"
assert not summary["region_domain_passed"]
assert hashlib.sha256(payload.read_bytes()).hexdigest() == summary["evidence"]["sha256"]
with zipfile.ZipFile(payload) as archive:
    entries = summary["evidence"]["members"]
    assert sorted(archive.namelist()) == sorted(row["name"] for row in entries)
    for row in entries:
        data = archive.read(row["name"])
        assert len(data) == row["bytes"]
        assert hashlib.sha256(data).hexdigest() == row["sha256"]
    receipt = json.loads(archive.read("qualification.json"))
    rows = receipt["rows"]
    assert len(rows) == summary["cases"] == 6
    outcomes = {}
    for row in rows:
        assert row["exit"] == 0
        name = str(row["count"]) + "-" + str(row["mode"]) + ".log"
        assert archive.read(name).decode() == row["output"]
        values = dict(part.split("=") for part in row["output"].strip().split())
        values = {key: int(value) for key, value in values.items()}
        assert values["count"] == row["count"] and values["mode"] == row["mode"]
        assert values["distance"] == 2 and values["spans"] == 9 * row["count"]
        outcomes[(row["count"], row["mode"])] = values
    for count in (4, 32767):
        row = outcomes[(count, 0)]
        assert row["result"] == 1 and row["distinct"] == count
        assert row["border"] == row["zero"] == 0
    for count, border in ((32768, 9), (33000, 2097)):
        row = outcomes[(count, 0)]
        assert row["result"] == 1 and row["distinct"] == count
        assert row["maxRegions"] == 32767 and row["border"] == border and row["zero"] == 0
    for mode in (1, 2):
        row = outcomes[(33000, mode)]
        assert row["result"] == row["maxRegions"] == row["distinct"] == row["border"] == 0
        assert row["zero"] == row["spans"]
    assert hashlib.sha256(archive.read("probe.cpp")).hexdigest() == receipt["source_sha256"]
assert summary["remaining"]["closed_by_this_diagnosis"] == 0
print("Verified six retained region-domain diagnosis cases; watershed qualification remains red")
