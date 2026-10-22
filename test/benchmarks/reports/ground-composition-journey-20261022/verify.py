"""Verify retained journey evidence; --current also checks the maintained test source."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import zipfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--current", action="store_true")
    args = parser.parse_args()
    folder = Path(__file__).resolve().parent
    proof = json.loads((folder / "qualification.json").read_text(encoding="utf-8"))
    if "linux_evidence_report" in proof:
        child_path = (folder / proof["linux_evidence_report"]).resolve()
        child = json.loads(child_path.read_text(encoding="utf-8"))
        assert child["passed"] and child["linux_contracts"] == 38
        assert child["archive_sha256"] == proof["linux_evidence_archive_sha256"]
        assert hashlib.sha256((child_path.parent / "evidence.zip").read_bytes()).hexdigest() == child["archive_sha256"]
    archive = folder / "evidence.zip"
    assert hashlib.sha256(archive.read_bytes()).hexdigest() == proof["archive_sha256"]
    with zipfile.ZipFile(archive) as bundle:
        assert set(bundle.namelist()) == {item["path"] for item in proof["files"]}
        for item in proof["files"]:
            data = bundle.read(item["path"])
            assert len(data) == item["bytes"]
            assert hashlib.sha256(data).hexdigest() == item["sha256"], item["path"]
        normalize = lambda data: "\n".join(line for line in data.decode().splitlines() if line)
        current = normalize(bundle.read("candidate-windows/tests.log"))
        reference = normalize(bundle.read("frozen-windows/tests.log"))
        assert current == reference
        rows = re.findall(r"result reverse=(\d) change=(\d) (.*)", current)
        assert {(int(direction), int(change)) for direction, change, _ in rows} == {
            (direction, change) for direction in range(2) for change in range(5)}
        assert len(rows) == proof["permanent_configurations"] == 10
        for direction, change, result in rows:
            if int(change) < 2:
                assert "arrived=2" in result
            else:
                expected = {2: 2, 3: 6, 4: 4}[int(change)]
                assert f"refused={expected} frames=8" in result
        assert json.loads(bundle.read("windows/regression.json"))["passed"]
        assert "RGN Java binding test suite passed" in bundle.read("windows/java.log").decode()
        assert "verifyPublication" in bundle.read("windows/java.log").decode()
        assert proof["general_cumulative_work_grant_proven"] is False
        if args.current:
            root = folder.parents[3]
            source = "native/tests/reservation_arrival_engine_tests.cpp"
            normalize_source = lambda data: data.replace(b"\r\n", b"\n")
            assert normalize_source((root / source).read_bytes()) == normalize_source(
                bundle.read("sources/" + source)), "maintained journey test changed"
    print("Retained evidence verified: ten C++ configurations, frozen/current agreement; bounded scope only")


if __name__ == "__main__":
    main()
