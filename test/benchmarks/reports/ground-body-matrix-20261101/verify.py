"""Verify retained diagnostics without building or repeating a physical journey."""
from pathlib import Path
import hashlib
import json
import lzma
import tarfile

report = Path(__file__).resolve().parent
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
    assert read("body-qualification.patch") == (report / "body-qualification.patch").read_bytes()
    results = json.loads((report / "results.json").read_text())
    for phase, cohorts in results["phases"].items():
        for cohort in cohorts:
            directory = phase + "-" + cohort["platform"]
            log = read(directory + "/native.log")
            assert hashlib.sha256(log).hexdigest() == cohort["native_log_sha256"]
            rows = [dict(word.split("=", 1) for word in line.split()[1:])
                    for line in log.decode().splitlines() if line.startswith("ground_body_result ")]
            assert len(rows) == len(cohort["results"])
            for original, row in zip(rows, cohort["results"]):
                assert all(row[key] == value for key, value in original.items())
                raw = read(row["csv"])
                assert len(raw) == row["csv_bytes"]
                assert hashlib.sha256(raw).hexdigest() == row["csv_sha256"]
            if phase == "probe":
                assert len(rows) == 15
                assert sum(r["returning"] == "1" for r in rows) == (
                    14 if cohort["platform"] == "windows" else 13)
assert not results["qualification"]
print("Verified all retained files, original 14/15 and 13/15 outcomes, and failed diagnostic phases.")
