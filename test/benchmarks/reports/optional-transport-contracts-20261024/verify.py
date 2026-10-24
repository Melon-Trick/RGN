"""Verify optional transport contracts and the source-reconciled FFI static review."""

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
    q = json.loads((folder / "qualification.json").read_text())
    assert q["passed"] and len(q["categories"]) == 5
    assert not q["limits"]["global_lint_qualified"]
    archive = folder / "evidence.zip"
    assert digest(archive.read_bytes()) == q["evidence_sha256"]
    with zipfile.ZipFile(archive) as z:
        manifest = json.loads(z.read("manifest.json"))
        assert set(z.namelist()) == set(manifest) | {"manifest.json"}
        for name, record in manifest.items():
            data = z.read(name)
            assert digest(data) == record["sha256"] and len(data) == record["bytes"]
        for source in q["sources"]:
            before = z.read("sources/before/" + source)
            after = z.read("sources/after/" + source)
            if "/ffi/" in source:
                old = b"                             {},\n                             *model});"
                assert before.count(old) == 1
                expected = before.replace(old, old.replace(b"*model", b"model"))
            else:
                assert before.count(b"snapshotExternalTo(copy, *id)") == 2
                assert before.count(b"snapshotExternalTo(live, *id)") == 1
                expected = before.replace(b"snapshotExternalTo(copy, *id)",
                                          b"snapshotExternalTo(copy, id)").replace(
                                              b"snapshotExternalTo(live, *id)",
                                              b"snapshotExternalTo(live, id)")
            assert expected == after
        before_errors = sum(
            ": error:" in line for name in manifest
            if name.startswith("runs/before-review/") and name.endswith(".log")
            for line in z.read(name).decode().splitlines())
        assert before_errors == 4
        final = json.loads(z.read("runs/final-review/receipt.json"))
        assert len(final) == 2 and all(row["exit"] == 0 for row in final)
        partial = json.loads(z.read("runs/full-review/qualification.json"))
        assert not partial["passed"] and partial["files"] == 83 and partial["source_unchanged"]
        ffi = [row for row in partial["rows"] if row["source"].startswith("native/src/ffi/")]
        fixture = [row for row in partial["rows"] if row not in ffi]
        assert len(ffi) == 82 and all(row["exit"] == 0 and not row["timeout"] for row in ffi)
        assert len(fixture) == 1 and fixture[0]["source"] == q["sources"][1]
        assert fixture[0]["exit"] == 1 and not fixture[0]["timeout"]
        frozen = json.loads(z.read("runs/full-review/source-before.json"))
        assert frozen == json.loads(z.read("runs/full-review/source-after.json"))
        current = json.loads(z.read("final-source-manifest.json"))
        assert set(current) == set(frozen)
        assert [path for path in frozen if frozen[path] != current[path]] == [q["sources"][1]]
        assert json.loads(z.read("composed-review.json"))["passed"]
        for record in q["feedback"].values():
            data = json.loads(z.read(record["path"]))
            assert data["passed"] and data["tests"] == record["tests"]
            assert all(stage["passed"] for stage in data["stages"])
        for path in q["java_logs"]:
            log = z.read(path).decode()
            assert "RGN Java binding test suite passed" in log
            assert "> Task :verifyPublication" in log and "BUILD SUCCESSFUL" in log
        for system in ("windows", "linux"):
            old = json.loads(z.read("identity/before-" + system + ".json"))
            new = json.loads(z.read("identity/final-" + system + ".json"))
            old_native = next(row for row in old if row["path"] == "native/librgn_native.a")
            new_native = next(row for row in new if row["path"] == "native/librgn_native.a")
            assert old_native == new_native
        memory = json.loads(z.read("runs/memory/qualification.json"))
        assert memory["passed"] and memory["allocator_fault_injection_preserved"]
        log = z.read("runs/memory/memory.log").decode()
        assert "430 allocs, 430 frees" in log and "0 errors from 0 contexts" in log
        assert "in use at exit: 0 bytes in 0 blocks" in log
        formatting = json.loads(z.read("format-baseline.json"))
        assert len(formatting) == 2 and formatting[0]["errors"] == formatting[1]["errors"]
        assert all(row["exit"] == 1 for row in formatting)
        assert all(row["exit"] == 0 for row in json.loads(z.read("changed-lines-format.json")))
        assert json.loads(z.read(q["documentation_feedback"]))["passed"]
        status = json.loads(z.read("status-reconciliation.json"))
        assert status["passed"] and status["catalog_after_source_identical"]
        assert status["obsolete_codec_paragraphs_reconciled"] == 2
        assert status["remaining_checked"] == 120 and status["remaining_open"] == 102
        header = z.read("status/" + status["header"]).replace(b"\r\n", b"\n")
        assert digest(header) == status["header_sha256"]
        if args.check_source:
            root = folder.parents[3]
            for path, expected in current.items():
                assert digest((root / path).read_bytes()) == expected, path
            assert (root / status["header"]).read_bytes().replace(b"\r\n", b"\n") == header
    print("Five categories verified:four optional round trips removed;82 FFI units and "
          "one fixture requalified;contracts/FFM/publication on both OS;Memcheck430 frees.")


if __name__ == "__main__":
    main()
