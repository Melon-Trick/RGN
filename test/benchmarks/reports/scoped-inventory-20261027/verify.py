"""Check archived runner evidence only; do not build or execute navigation."""
import argparse
import hashlib
import json
from pathlib import Path
import zipfile


def digest(value):
    return hashlib.sha256(value).hexdigest()


def verify(check_source=False):
    report = Path(__file__).resolve().parent
    qualification = json.loads((report / "qualification.json").read_text())
    assert digest((report / "evidence.zip").read_bytes()) == qualification["archive_sha256"]
    with zipfile.ZipFile(report / "evidence.zip") as archive:
        manifest = json.loads(archive.read("MANIFEST.json"))
        assert set(archive.namelist()) == set(manifest) | {"MANIFEST.json"}
        for name, entry in manifest.items():
            data = archive.read(name)
            assert len(data) == entry["bytes"] and digest(data) == entry["sha256"]
        for name, sha in qualification["source_sha256"].items():
            assert digest(archive.read("after/" + name).replace(b"\r\n", b"\n")) == sha
            if check_source:
                assert digest((report.parents[3] / name).read_bytes().replace(b"\r\n", b"\n")) == sha
        for prefix, tests in (("scratch/windows-", "scratch/windows-tests.stderr"),
                              ("scratch/linux/", "scratch/linux/tests.stderr")):
            runs = json.loads(archive.read(prefix + "result.json"))["runs"]
            assert len(runs) == 3 and all(run["exit_code"] == 0 for run in runs)
            log = archive.read(tests).decode()
            assert "Ran 28 tests" in log and log.rstrip().endswith("OK")
            plan = json.loads(archive.read(prefix + "plan.stdout"))
            assert plan["change_inventory"] == "declared-paths"
            assert plan["scopes"] == ["tools"] and len(plan["declared_paths"]) == 4
        for folder in ("scratch/feedback-windows/", "scratch/linux/feedback/"):
            names = [name for name in manifest if name.startswith(folder) and name.endswith("/regression.json")]
            assert len(names) == 1
            record = json.loads(archive.read(names[0]))
            assert record["passed"] and record["change_inventory"] == "declared-paths"
            assert [stage["name"] for stage in record["stages"]] == ["diff", "revision"]
            declared = record["declared_paths"]
            command = record["stages"][0]["command"]
            assert command[command.index("--") + 1:] == [":(top,literal)" + name for name in declared]
            assert record["changed_files"] == declared
        prior = json.loads(archive.read("scratch/initial-environment.json"))
        assert prior["exit_code"] == 1 and prior["errors_reported"] == 18
    print("scoped-inventory: five runner categories verified; 28 tests per OS, no navigation campaign")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check-source", action="store_true")
    verify(parser.parse_args().check_source)
