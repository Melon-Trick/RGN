"""Verify retained evidence and optionally only the nine changed source inputs."""
import argparse
import hashlib
import json
from pathlib import Path
import tarfile


def verify(check_source=False):
    report = Path(__file__).resolve().parent
    metadata = json.loads((report / "archive.json").read_text(encoding="utf-8"))
    archive = report / "evidence.tar.xz"
    assert archive.stat().st_size == metadata["bytes"]
    assert hashlib.sha256(archive.read_bytes()).hexdigest() == metadata["sha256"]
    with tarfile.open(archive) as contents:
        actual = {item.name: {"bytes": item.size,
                             "sha256": hashlib.sha256(contents.extractfile(item).read()).hexdigest()}
                  for item in contents.getmembers() if item.isfile()}
    assert actual == metadata["files"]
    qualification = json.loads((report / "qualification.json").read_text(encoding="utf-8"))
    assert qualification["strict_units_passed"] == 6
    assert qualification["production_cognitive_units_passed"] == 5
    assert qualification["unchanged_test_cognitive"]["score"] == 55
    rendering = json.loads((report / "render.json").read_text(encoding="utf-8"))
    assert hashlib.sha256((report / "outcomes.csv").read_bytes()).hexdigest() == rendering["source_csv_sha256"]
    assert hashlib.sha256((report / "outcomes.png").read_bytes()).hexdigest() == rendering["image_sha256"]
    if check_source:
        root = report.parents[3]
        inputs = json.loads((report / "inputs.json").read_text(encoding="utf-8"))
        for name, expected in inputs.items():
            data = (root / name).read_bytes().replace(b"\r\n", b"\n")
            assert hashlib.sha256(data).hexdigest() == expected, name
    print("Retained archive verified; targeted input check=" + str(check_source))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check-source", action="store_true")
    verify(parser.parse_args().check_source)
