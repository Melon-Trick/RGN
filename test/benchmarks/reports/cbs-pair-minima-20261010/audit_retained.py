"""Verify retained complete native reports and exclusive accepted-work ledgers."""
import argparse
import hashlib
import json
from pathlib import Path
import zipfile


def stable(value):
    if isinstance(value, dict):
        return {k: stable(v) for k, v in value.items() if not k.endswith(("_ms", "_ns"))}
    if isinstance(value, list):
        return [stable(v) for v in value]
    return value


def audit(folder):
    load = lambda name: json.loads((folder / name).read_text(encoding="utf-8"))
    manifest = load("native-manifest.json")
    with zipfile.ZipFile(folder / "native-reports.zip") as archive:
        assert len({entry["path"] for entry in manifest}) == len(manifest)
        assert set(archive.namelist()) == {entry["path"] for entry in manifest}
        for entry in manifest:
            payload = archive.read(entry["path"])
            assert len(payload) == entry["bytes"]
            assert hashlib.sha256(payload).hexdigest() == entry["sha256"]
        observations = load("measurements.json")
        candidates = load("candidate-measurements.json")
        assert len(observations) == len(candidates) == 6
        assert len({(r["name"], r["mode"]) for r in observations}) == 6
        for row, candidate in zip(observations, candidates, strict=True):
            name = row["name"] + "-" + row["mode"]
            reports = [json.loads(archive.read(name + "/" + role + "/report.json"))
                       for role in ("reference", "observer", "stronger_floor")]
            scenes = [json.loads(archive.read(name + "/" + role + "/scene.json"))
                      for role in ("reference", "observer", "stronger_floor")]
            assert scenes[0] == scenes[1] == scenes[2]
            assert stable(reports[0]) == stable(reports[1]) == stable(reports[2])
            assert reports[0]["reservations"]["cbs"] == row["configuration"]
            for role in ("observer", "stronger_floor"):
                log = archive.read(name + "/" + role + "/run.log").decode("utf-8")
                assert "RGN_CBS_MINIMUM_MISMATCH" not in log
                profiles = [json.loads(line.removeprefix("RGN_CBS_MINIMUM_PROFILE"))
                            for line in log.splitlines() if line.startswith("RGN_CBS_MINIMUM_PROFILE")]
                assert [p["work"] for p in profiles] == [p["work"] for p in row["observations"]]
            work = sum(sum(sum(phase) for phase in p["work"]) for p in row["observations"])
            assert work == row["catalog"]["expansions"]
            assert candidate["safety"]["safety_passed"]
            assert candidate["catalog"] == row["catalog"] == reports[0]["reservations"]["catalog_result"]
            assert candidate["arrivals"] == row["arrivals"]
            assert row["arrivals"] == (0 if row["mode"] == "exact" else 24)
            assert row["catalog"]["status"] == (4 if row["mode"] == "exact" else 0)
    assert load("stronger-floor/regression.json")["changes"] == []
    print("Retained archive: 18 complete reports; six comparisons and ledgers passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path, nargs="?", default=Path(__file__).resolve().parent)
    audit(parser.parse_args().folder)
