"""Verify the retained Java relocation evidence, optionally its current source inputs."""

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
    q = json.loads((REPORT / "qualification.json").read_text(encoding="utf-8"))
    archive = REPORT / "evidence.tar.xz"
    assert sha(archive.read_bytes()) == q["archive_sha256"]
    files = {}
    with tarfile.open(archive, "r:xz") as container:
        for item in container:
            path = PurePosixPath(item.name)
            assert item.isfile() and not path.is_absolute() and ".." not in path.parts and item.name not in files
            files[item.name] = container.extractfile(item).read()
    assert {name: sha(data) for name, data in files.items()} == q["files"]

    def data(name):
        return json.loads(files["raw/" + name])

    preserved = data("source-preservation.json")
    assert preserved["java_sources"] == 710 and preserved["csv_resources"] == 4
    assert preserved["unchanged_java_and_csv"] and preserved["old_wrappers_removed"]
    ledger = data("review-ledger-move.json")
    assert ledger == dict(candidates=1083, ids_unchanged=True, decisions_unchanged=True, only_physical_occurrences_changed=True)
    for host in ("windows", "linux"):
        cohort = q["python"][host]
        receipt = data(cohort)
        assert receipt["passed"] and len(receipt["python_tests"]) == 8
        total = 0
        for name in receipt["python_tests"]:
            log = files["raw/" + str(PurePosixPath(cohort).parent / ("python-" + Path(name).stem + ".log"))].decode()
            total += int(re.search(r"Ran (\d+) tests? in", log).group(1))
            if name == "test_java_runner_output.py":
                assert ("skipped=2" in log) == (host == "linux")
        assert total == 85
        native = data(q["native"][host])
        assert native["passed"] and native["tests"] == 5 and not native["selection"]["java"] and not native["selection"]["python"]
        junit = ET.fromstring(files["raw/" + str(PurePosixPath(q["native"][host]).parent / "tests.xml")])
        cases = list(junit.iter("testcase"))
        assert len(cases) == 5 and all(not any(list(case.iter(tag)) for tag in ("failure", "error", "skipped")) for case in cases)
        native_preserved = data("native-" + host + "/preservation.json")
        assert native_preserved["exit"] == 0 and native_preserved["before"] == native_preserved["after"]
        assert native_preserved["cached_tools_before"] == native_preserved["cached_tools_after"]
        assert native_preserved["recipes_before_sha256"] == native_preserved["recipes_after_sha256"]
        java = data("java-" + host + "/preservation.json")
        assert java["classes"] == 1159 and java["classes_identical"] and java["configured_output_cleaned"]
        assert java["jar_identity"]["navigation-0.2.0-SNAPSHOT.jar"]
        assert java["jar_identity"]["navigation-0.2.0-SNAPSHOT-javadoc.jar"]
        jar = data("sources-jar-" + host + ".json")
        assert jar["changed_entries"] == ["fr/vriege/rgn/internal/calls/README.md"] and jar["only_documented_source_path_replacement"]
        assert data("smoke-" + host + "/result.json")["passed"]
    items = re.findall(r"^\s*[-*] \[([ xX])\]", files["sources/remaining.md"].decode(), re.MULTILINE)
    assert (sum(mark.lower() == "x" for mark in items), len(items)) == (128, 222)
    assert not data("legacy-provenance-check.json")["matches"]
    retirement = json.loads(files["retirement.json"])
    for path, record in retirement["build/java-module-layout-20261030"].items():
        raw = files["raw/" + path]
        assert sha(raw) == record["sha256"] and len(raw) == record["bytes"]
    storage_path = REPORT / "storage.json"
    if storage_path.exists():
        storage = json.loads(storage_path.read_text(encoding="utf-8"))
        for owner in storage["retired"]:
            expected = retirement[owner["root"]]
            assert owner["absent"] and owner["files"] == len(expected)
            assert owner["logicalBytes"] == sum(record["bytes"] for record in expected.values())
    if args.check_source:
        for path, digest in q["source_sha256"].items():
            assert sha((ROOT / path).read_bytes().replace(b"\r\n", b"\n")) == digest, path
        assert not (ROOT / "bindings/java/src").exists()
    assert sha((REPORT / "outcomes.png").read_bytes()) == q["outcomes_sha256"]
    print("Verified Java relocation: 710 sources, 1159 classes/OS, 85 selected Python tests/OS, 5 CTests/OS and targeted FFM; no global qualification.")


if __name__ == "__main__":
    main()
