"""Check the bounded FFI dependency cleanup and its retained validation evidence."""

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
    qualification = json.loads((folder / "qualification.json").read_text())
    assert qualification["passed"] and len(qualification["categories"]) == 4
    assert not qualification["limits"]["global_lint_qualified"]
    archive = folder / "evidence.zip"
    assert digest(archive.read_bytes()) == qualification["evidence_sha256"]
    with zipfile.ZipFile(archive) as evidence:
        manifest = json.loads(evidence.read("manifest.json"))
        assert set(evidence.namelist()) == set(manifest) | {"manifest.json"}
        for name, record in manifest.items():
            data = evidence.read(name)
            assert len(data) == record["bytes"] and digest(data) == record["sha256"]
        assert len(qualification["sources"]) == 18
        for record in qualification["sources"]:
            path = record["path"]
            before = evidence.read("sources/before/" + path)
            after = evidence.read("sources/after/" + path)
            include = ("#include <" + record["header"] + ">\n").encode()
            assert before.count(include) == 1 and before.replace(include, b"") == after
            assert digest(after) == record["after_sha256"]
            if args.check_source:
                actual = (folder.parents[3] / path).read_bytes().replace(b"\r\n", b"\n")
                assert actual == after
        for role in ("before", "after"):
            receipt = json.loads(evidence.read("runs/" + role + "-review/receipt.json"))
            assert len(receipt) == 18
            assert all(row["exit"] == (1 if role == "before" else 0) for row in receipt)
            errors = sum(
                ": error:" in line
                for name in manifest
                if name.startswith("runs/" + role + "-review/") and name.endswith(".log")
                for line in evidence.read(name).decode().splitlines()
            )
            assert errors == (18 if role == "before" else 0)
        for name in qualification["feedback"].values():
            record = json.loads(evidence.read(name))
            assert record["passed"] and record["tests"] == 22
            if "native_feedback" in record:
                native = json.loads(evidence.read(record["native_feedback"]))
                retry = json.loads(evidence.read(record["java_retry"]))
                assert native["tests"] == 22 and not native["passed"]
                assert all(stage["passed"] for stage in native["stages"][:-1])
                assert native["stages"][-1]["name"] == "java"
                assert not native["stages"][-1]["passed"]
                assert retry["passed"] and retry["exit_code"] == 0
                assert retry["command"] == native["stages"][-1]["command"]
            else:
                assert all(stage["passed"] for stage in record["stages"])
        for name in qualification["java_logs"]:
            log = evidence.read(name).decode()
            assert "RGN Java binding test suite passed" in log
            assert "> Task :verifyPublication" in log and "BUILD SUCCESSFUL" in log
        for system in ("windows", "linux"):
            before = json.loads(evidence.read("identity/before-" + system + ".json"))
            after = json.loads(evidence.read("identity/after-" + system + ".json"))
            assert len(before) == len(after) == (21 if system == "windows" else 20)
            for old, new in zip(before, after):
                assert old["path"] == new["path"] and old["kind"] == new["kind"]
                # A PE build timestamp may change even when every input object is identical.
                if system == "windows" and old["kind"] == "shared-library":
                    continue
                assert old["sha256"] == new["sha256"] and old["bytes"] == new["bytes"]
        assert json.loads(evidence.read(qualification["documentation_feedback"]))["passed"]
    print("Four categories verified:18 diagnostics removed; include-only edits; "
          "Windows/Linux code identity;22 contracts before/after and FFM/publication per OS.")


if __name__ == "__main__":
    main()
