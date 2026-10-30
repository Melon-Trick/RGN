"""Verify retained build-graph evidence; optionally compare qualified source bytes."""

import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import tarfile
import xml.etree.ElementTree as ET

REPORT = Path(__file__).resolve().parent
ROOT = REPORT.parents[3]


def sha(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check-source", action="store_true")
    args = parser.parse_args()
    manifest = json.loads((REPORT / "qualification.json").read_text(encoding="utf-8"))
    archive = REPORT / "evidence.tar.xz"
    assert sha(archive.read_bytes()) == manifest["archive_sha256"]
    with tarfile.open(archive, "r:xz") as container:
        files = {}
        for member in container:
            path = PurePosixPath(member.name)
            assert member.isfile() and not path.is_absolute() and ".." not in path.parts
            assert member.name not in files
            files[member.name] = container.extractfile(member).read()
    assert {name: sha(data) for name, data in files.items()} == manifest["files"]
    remaining = re.findall(r"^\s*[-*] \[([ xX])\]", files["sources/remaining.md"].decode("utf-8"), re.MULTILINE)
    assert (sum(mark.lower() == "x" for mark in remaining), len(remaining)) == (128, 222)

    def read(name):
        return files["raw/" + name].decode("utf-8")

    def data(name):
        return json.loads(read(name))

    for host, cohorts in manifest["cohorts"].items():
        python = data(cohorts["python"])
        assert python["passed"] and python["python_tests"] == ["test_gradle_native.py", "test_development.py"]
        assert all(stage["passed"] for stage in python["stages"])
        parent = str(PurePosixPath(cohorts["python"]).parent)
        for module, count in (("gradle_native", 8), ("development", 22)):
            assert re.search(rf"Ran {count} tests in ", read(parent + f"/python-test_{module}.log"))
        for key, test in (("engine", "vector-norm"), ("studio", "editor-scene-geometry")):
            receipt = data(cohorts[key])
            assert receipt["passed"] and receipt["tests"] == 1
            assert receipt["selection"]["tests"] == [test]
            assert not receipt["selection"]["java"] and not receipt["selection"]["python"]
            junit = ET.fromstring(read(str(PurePosixPath(cohorts[key]).parent) + "/tests.xml"))
            cases = list(junit.iter("testcase"))
            assert len(cases) == 1 and cases[0].get("name") == "rgn." + test
            assert not any(list(cases[0].iter(tag)) for tag in ("failure", "error", "skipped"))
        ownership = data(cohorts["ownership"])
        assert ownership["before"] == ownership["after"]
        assert len(ownership["before"]) == (7 if host == "Windows" else 6)
        java = read(cohorts["java"])
        assert "BUILD SUCCESSFUL" in java
        assert all(":rgn-java:" + task in java for task in ("contractTest", "check", "verifyPublication"))
        assert all(":rgn-" + module + ":verifyNative" not in java for module in ("engine", "studio"))
        assert all(identity in read(cohorts["projects"]) for identity in ("'RGN'", "':rgn-engine'", "':rgn-java'", "':rgn-studio'"))
    lease = data("lease.json")
    assert lease["passed"] and len(lease["negative"]) == len(lease["serialized"]) == 2
    assert sum(case["rejected"] for case in lease["negative"]) == 1
    first, second = lease["serialized"]
    assert not first["rejected"] and not second["rejected"] and first["finished"] <= second["started"]
    for host in data("publication.json"):
        artifacts = host["artifacts"]
        assert set(artifacts) == {"jar", "module", "jar:javadoc", "jar:sources", "pom"}
        assert artifacts["pom"]["gav"] == ["fr.vriege.rgn", "navigation", "0.2.0-SNAPSHOT"]
        component = artifacts["module"]["component"]
        assert [component[key] for key in ("group", "module", "version")] == ["fr.vriege.rgn", "navigation", "0.2.0-SNAPSHOT"]
        assert artifacts["jar"]["module_info"] and artifacts["jar"]["entries"] > 1
    assert data("linux-scratch.json")["verified_copy"]
    assert data("inspector-parse.json")["errors"] == 0
    assert all(item["before"] == item["after"] for item in manifest["wrapper_moves"])
    retirement = json.loads((REPORT / "retire-input.json").read_text(encoding="utf-8"))
    for path, record in retirement["roots"]["build/gradle-facade-20261030"].items():
        raw = files["raw/" + path]
        assert len(raw) == record["bytes"] and sha(raw) == record["sha256"]
    storage_path = REPORT / "storage.json"
    if storage_path.exists():
        storage = json.loads(storage_path.read_text(encoding="utf-8"))
        for owner in storage["retired"]:
            expected = retirement["roots"][owner["root"]]
            assert owner["absent"] and owner["files"] == len(expected)
            assert owner["logicalBytes"] == sum(record["bytes"] for record in expected.values())
    if args.check_source:
        for path, expected in manifest["source_sha256"].items():
            current = (ROOT / path).read_bytes()
            if not path.endswith(".jar"):
                current = current.replace(b"\r\n", b"\n")
            assert sha(current) == expected, path
        assert all(not (ROOT / path).exists() for path in manifest["removed_paths"])
    print(f"Verified 5 build categories, 30 Python tests and 2 CTests per OS, {len(files)} retained files; scope only.")


if __name__ == "__main__":
    main()
