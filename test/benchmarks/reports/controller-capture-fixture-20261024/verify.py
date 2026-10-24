"""Verify checked fixture reads and retained controller-capture ownership assertions."""

import argparse
import hashlib
import json
from pathlib import Path
import zipfile


def digest(data):
    return hashlib.sha256(data).hexdigest()


def body(data):
    return "\n".join(line for line in data.decode().splitlines()
                     if line.strip() and not line.startswith("#include")
                     and not line.strip().startswith("//"))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check-source", action="store_true")
    args = parser.parse_args()
    folder = Path(__file__).resolve().parent
    q = json.loads((folder / "qualification.json").read_text())
    assert q["passed"] and len(q["categories"]) == 5
    assert not q["limits"]["production_changed"] and not q["limits"]["global_lint_qualified"]
    archive = folder / "evidence.zip"
    assert digest(archive.read_bytes()) == q["evidence_sha256"]
    with zipfile.ZipFile(archive) as z:
        manifest = json.loads(z.read("manifest.json"))
        assert set(z.namelist()) == set(manifest) | {"manifest.json"}
        for name, record in manifest.items():
            data = z.read(name)
            assert digest(data) == record["sha256"] and len(data) == record["bytes"]
        before, after = z.read("sources/before.cpp"), z.read("sources/after.cpp")
        old = b"*motion_detail::controllerIdentifierStorage(source.agent())"
        new = b"motion_detail::controllerIdentifierStorage(source.agent()).value()"
        assert before.count(old) == after.count(new) == 3
        assert body(before.replace(old, new)) == body(after)
        assert after.count(b"NOLINTNEXTLINE(bugprone-use-after-move)") == 2
        assert body(z.read("sources/preformat.cpp")) == body(after)
        contracts = json.loads(z.read("production-contracts.json"))
        for path, expected in contracts.items():
            assert digest(z.read("sources/production/" + path)) == expected
        for role, errors in (("before", 17), ("after", 0), ("final", 0)):
            receipt = json.loads(z.read("runs/" + role + "-review/receipt.json"))
            assert receipt["exit"] == (1 if errors else 0)
            assert sum(": error:" in line for line in z.read(
                "runs/" + role + "-review/review.log").decode().splitlines()) == errors
        for path in q["feedback"].values():
            record = json.loads(z.read(path))
            assert record["passed"] and record["tests"] == 4
            assert all(stage["passed"] for stage in record["stages"])
        for system in ("windows", "linux"):
            assert z.read("identity/before-" + system + ".json") == z.read(
                "identity/final-" + system + ".json")
        assert json.loads(z.read("identity/final-test-objects.json")) == json.loads(
            z.read("identity/preformat-test-objects.json"))
        probes = json.loads(z.read(q["probes"] + "/qualification.json"))
        assert probes["passed"] and len(probes["rows"]) == 6
        for row in probes["rows"]:
            assert row["passed"] and row["exit"] == (0 if row["expected_success"] else 1)
        assert json.loads(z.read(q["probes"] + "/memory.json"))["passed"]
        memory = z.read(q["probes"] + "/memcheck.log").decode()
        assert "191 allocs, 191 frees" in memory and "0 errors from 0 contexts" in memory
        assert "in use at exit: 0 bytes in 0 blocks" in memory
        assert json.loads(z.read(q["documentation_feedback"]))["passed"]
        if args.check_source:
            root = folder.parents[3]
            assert (root / q["source"]).read_bytes().replace(b"\r\n", b"\n") == after
            for path, expected in contracts.items():
                assert digest((root / path).read_bytes()) == expected
    print("Five categories verified:17 diagnostics resolved;checked fixture reads;"
          "two ownership assertions preserved;five negative probes;Windows/Linux contracts;Memcheck.")


if __name__ == "__main__":
    main()
