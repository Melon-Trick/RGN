"""Verify retained bytes and scoped receipts; never infer global qualification."""

import hashlib
import json
from pathlib import Path
import xml.etree.ElementTree as ET
from zipfile import ZipFile


def verify(folder):
    proof = json.loads((folder / "qualification.json").read_text(encoding="utf-8"))
    path = folder / proof["archive"]["file"]
    assert path.stat().st_size == proof["archive"]["bytes"]
    assert hashlib.sha256(path.read_bytes()).hexdigest() == proof["archive"]["sha256"]
    with ZipFile(path) as archive:
        manifest = {row["name"]: row for row in proof["manifest"]}
        assert len(manifest) == len(proof["manifest"]) == len(archive.namelist())
        assert set(archive.namelist()) == set(manifest)
        for name, row in manifest.items():
            data = archive.read(name)
            assert len(data) == row["bytes"]
            assert hashlib.sha256(data).hexdigest() == row["sha256"]
        assert not json.loads(archive.read(proof["red_receipt"]))["passed"]
        for name in proof["receipts"].values():
            cases = ET.fromstring(archive.read(name)).findall(".//testcase")
            assert len(cases) == proof["platform_tests"]
            assert not any(case.find(tag) is not None for case in cases
                           for tag in ("failure", "error", "skipped"))
        for side in ("reference-linux", "corrected-linux"):
            native = json.loads(archive.read(side + "/report.json"))
            assert sum(actor["arrival_s"] is not None for actor in native["agents"]) == 15
            assert sum(actor["terminal_observed"] for actor in native["agents"]) == 52
        assert proof["reference_comparison"]["passed"]
    print("Assigned-subset regression, four contracts per platform and recorded limits verified")


if __name__ == "__main__":
    verify(Path(__file__).resolve().parent)
