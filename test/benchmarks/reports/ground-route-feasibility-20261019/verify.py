"""Verify retained conditional Ground evidence; this never qualifies production."""
from pathlib import Path
import hashlib
import json
import tarfile


def verify(root):
    qualification = json.loads((root / "qualification.json").read_text(encoding="utf-8"))
    path = root / "evidence.tar.gz"
    assert hashlib.sha256(path.read_bytes()).hexdigest() == qualification["archive_sha256"]
    assert path.stat().st_size == qualification["archive_bytes"]
    with tarfile.open(path, "r:gz") as archive:
        expected = qualification["members"]
        assert len(archive.getmembers()) == len(expected)
        assert set(archive.getnames()) == set(expected)
        for member in archive:
            assert member.isfile()
            data = archive.extractfile(member).read()
            assert len(data) == expected[member.name]["bytes"]
            assert hashlib.sha256(data).hexdigest() == expected[member.name]["sha256"]

        def read(name):
            return json.load(archive.extractfile(name))

        individual = read("captured-counterexample/independent-audit.json")
        assert individual["passed"] and len(individual["rows"]) == 6
        assert all(row["passed"] and all(row["checks"].values()) for row in individual["rows"])
        for folder in ["joint-final", "joint-repro"]:
            result = read(folder + "/result.json")
            audit = read(folder + "/collective-audit.json")
            assert result["passed"] and result["new_arrivals"] == 6 and result["additional_steps"] == 507
            assert audit["passed"] and all(audit["checks"].values()) and audit["frames"] == 509
            assert (audit["initial_terminal"], audit["final_terminal"]) == (58, 64)
        for folder, actor in [("production-forward-local", 59), ("production-reverse-local", 38)]:
            result = read(folder + "/result.json")
            last = result["preparations"][-1]
            assert not result["passed"] and result["error"] == "native repair preparation refused"
            assert last["actor"] == actor and last["route_status"] == 4
            assert last["preparation_checks"] == last["pair_limit"] == 100000
        result = read("production-shuffle-local/result.json")
        audit = read("production-shuffle-local/collective-audit.json")
        assert not result["passed"] and result["new_arrivals"] == 13 and result["additional_steps"] == 3600
        assert audit["physics_passed"] and not audit["all_terminal"] and all(audit["checks"].values())
        assert (audit["initial_terminal"], audit["final_terminal"]) == (46, 59)
        assert audit["pending"] == [3, 14, 22, 51, 59]
        identity = read("joint-build/identity.json")
        assert identity["passed"] and all(stage["exit"] == 0 for stage in identity["stages"])
        for name, digest in identity["sources"].items():
            assert hashlib.sha256(archive.extractfile("sources/" + name).read()).hexdigest() == digest
        for folder in ["joint-final", "joint-repro", "production-forward-local",
                       "production-reverse-local", "production-shuffle-local"]:
            assert read(folder + "/command.json")["binary_sha256"] == identity["sha256"]
    assert qualification["evidence_verified"]
    assert not qualification["production_integration_allowed"] and not qualification["ground_closure_allowed"]
    print(f"{len(expected)} membres vérifiés ; preuve conditionnelle et refus conservés ; aucune intégration.")


if __name__ == "__main__":
    verify(Path(__file__).resolve().parent)
