"""Recheck retained bytes and native replay facts; no global qualification."""
import hashlib
import json
from pathlib import Path
import tarfile
import xml.etree.ElementTree as ET


def verify(folder):
    proof = json.loads((folder / "qualification.json").read_text(encoding="utf-8"))
    archive = folder / proof["archive"]["file"]
    assert archive.stat().st_size == proof["archive"]["bytes"]
    assert hashlib.sha256(archive.read_bytes()).hexdigest() == proof["archive"]["sha256"]
    expected = {row["name"]: row for row in proof["manifest"]}
    assert len(expected) == len(proof["manifest"])
    contents = {}
    with tarfile.open(archive, "r|gz") as stream:
        for member in stream:
            assert member.isfile() and member.name in expected and member.name not in contents
            data = stream.extractfile(member).read()
            row = expected[member.name]
            assert len(data) == row["bytes"]
            assert hashlib.sha256(data).hexdigest() == row["sha256"]
            contents[member.name] = data
    assert set(contents) == set(expected)
    for platform, path in proof["platform_receipts"].items():
        cases = ET.fromstring(contents[path]).findall(".//testcase")
        assert len(cases) == proof["platform_tests"][platform]
        assert not any(case.find(tag) is not None for case in cases for tag in ("failure", "error", "skipped"))
    for platform, path in proof["java_receipts"].items():
        receipt = json.loads(contents[path])
        assert all(stage["passed"] for stage in receipt["stages"] if stage["name"] == "java")
        assert any(stage["name"] == "java" for stage in receipt["stages"])
    for platform, prefix in proof["sdk_campaigns"].items():
        campaign = json.loads(contents[prefix + "/qualification.json"])
        assert campaign["passed"]
        total = 0
        modes = {}
        for case in campaign["cases"]:
            name = case["case"]
            prepared = json.loads(contents[prefix + "/" + name + ".json"])["results"]
            references = {mode: json.loads(contents[prefix + "/" + name + "-ordinary-" + str(mode) + ".json"])["results"]
                          for mode in (0, 1)}
            for row in prepared:
                mode = row["selected_mode"]
                modes[mode] = modes.get(mode, 0) + 1
                old = next(item for item in references[mode] if item["actor"] == row["actor"])
                for key in ("states", "schedule_status", "schedule_steps", "terminal_position",
                            "route_points", "route_status", "plan_status", "schedule_maximum_steps"):
                    assert row[key] == old[key]
                assert row["schedule_status"] == 0 and row["retained_after_return"] == 0
                assert row["preparation"]["physical_steps"] <= row["schedule_maximum_steps"]
                total += 1
        assert total == proof["sdk_forecasts"][platform]
        assert modes == {0: 47, 1: 3}
    print("Retained platform contracts, Java and same-platform native forecasts verified")


if __name__ == "__main__":
    verify(Path(__file__).resolve().parent)
