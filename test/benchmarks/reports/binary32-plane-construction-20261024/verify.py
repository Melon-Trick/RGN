"""Verify retained kernel evidence; never turn artifact integrity into a new test run."""

import argparse
import hashlib
import json
from pathlib import Path
import zipfile


def digest(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check-source", action="store_true")
    args = parser.parse_args()
    folder = Path(__file__).resolve().parent
    manifest = json.loads((folder / "manifest.json").read_text(encoding="utf-8"))
    for name, expected in manifest["files"].items():
        assert digest((folder / name).read_bytes()) == expected, name
    with zipfile.ZipFile(folder / "evidence.zip") as archive:
        assert set(archive.namelist()) == set(manifest["archive_members"])
        assert len(archive.namelist()) == len(set(archive.namelist()))
        for name, expected in manifest["archive_members"].items():
            assert digest(archive.read(name)) == expected, name
        for name in ("kernel-windows/regression.json", "kernel-linux/regression.json"):
            receipt = json.loads(archive.read(name))
            assert receipt["passed"] and receipt["tests"] == 4
            assert len(receipt["selected_tests"]) == 4
        memory = json.loads(archive.read("memory/qualification.json"))
        assert memory["passed"] and all(row["exit"] == 0 for row in memory["rows"])
        review = json.loads(archive.read("strict/qualification.json"))
        assert len(review) == 3 and all(row["exit"] == 0 for row in review)
    qualified = json.loads((folder / "qualification.json").read_text(encoding="utf-8"))
    assert qualified["kernel_qualified"] and not qualified["ground_integration_qualified"]
    if args.check_source:
        root = folder.parents[3]
        for name, expected in qualified["kernel_source_manifest"].items():
            assert digest((root / name).read_bytes()) == expected, name
    print("Retained kernel evidence verified; Ground integration remains unqualified.")


if __name__ == "__main__":
    main()
