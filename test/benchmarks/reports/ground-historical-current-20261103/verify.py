"""Verify native captures, original inputs and conclusions without rebuilding RGN."""
import argparse
import hashlib
import json
from pathlib import Path
import sys
import tarfile
import zipfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
sys.path[:0] = [str(ROOT / "modules/rgn-studio/tests"), str(ROOT / "modules/rgn-studio")]
from crowd_audit import audit
from crowd_transform import quarter_turn
from gui_parity import behavior
from campaign.outcomes import summarize_outcomes


def digest(raw):
    return hashlib.sha256(raw).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--audit", action="store_true", help="Recompute swept-body audits too")
    args = parser.parse_args()
    manifest = json.loads((HERE / "manifest.json").read_text(encoding="utf-8"))
    analysis_bytes = (HERE / "analysis.json").read_bytes()
    analysis = json.loads(analysis_bytes)
    entries = {row["name"]: row for row in manifest["entries"]}
    # Git checks out text with the host's declared line endings. Preserve/hash
    # archived bytes exactly; compare current source text with only CRLF folded.
    sources = {"sources/" + source: (ROOT / source).read_bytes().replace(b"\r\n", b"\n")
               for source in ("modules/rgn-studio/tests/crowd_audit.py", "modules/rgn-studio/tests/gui_parity.py",
                              "modules/rgn-studio/tests/crowd_transform.py", "modules/rgn-studio/campaign/outcomes.py")}
    evidence = HERE / "evidence.tar.xz"
    assert evidence.stat().st_size == manifest["archive_bytes"]
    assert digest(evidence.read_bytes()) == manifest["archive_sha256"]
    original_path = ROOT / "test/benchmarks/reports/ground-congestion-diagnosis-20261014/matrix.zip"
    assert digest(original_path.read_bytes()) == "34f852c42675f1485bf83f16e6eee36b27deaf8ccc3eab99fe374d45ef111d57"
    expected = {("replay", r["case"]): r for r in analysis["matrix"]}
    expected.update({("population", r["case"]): r for r in analysis["population"]})
    scenes, seen, reports = {}, set(), []
    with zipfile.ZipFile(original_path) as original, tarfile.open(evidence, mode="r|xz") as archive:
        original_scene = json.loads(original.read("baseline/forward/counterflow64/scene.json"))
        for entry in archive:
            assert entry.isfile() and entry.name not in seen
            seen.add(entry.name)
            raw = archive.extractfile(entry).read()
            known = entries[entry.name]
            assert len(raw) == known["bytes"] and digest(raw) == known["sha256"]
            if entry.name == "analysis.json":
                assert json.loads(raw) == analysis
            if entry.name in sources:
                assert raw.replace(b"\r\n", b"\n") == sources[entry.name]
            if not entry.name.startswith("capture/"):
                continue
            _, group, case, platform, name = entry.name.split("/")
            row = expected[(group, case)]
            key = group, case, platform
            if name == "scene.json":
                scene = json.loads(raw)
                assert digest(raw) == row["current"]["source_sha256"]
                if group == "replay":
                    assert raw == original.read(row["current"]["member"])
                else:
                    source = quarter_turn(original_scene) if "quarter-turn" in case else original_scene
                    reconstructed = dict(source)
                    by_name = {a["name"]: a for a in source["actors"]}
                    reconstructed["actors"] = [by_name[a["name"]] for a in scene["actors"]]
                    assert reconstructed == scene
                    assert len({a["name"] for a in scene["actors"]}) == len(scene["actors"])
                scenes[key] = scene
            elif name == "report.json":
                scene = scenes.pop(key)
                report = json.loads(raw)
                reference = row["current"]
                expected_sha = reference["report_sha256"] if platform == "linux" else row["windows_report_sha256"]
                assert digest(raw) == expected_sha
                canonical = json.dumps(behavior(report), sort_keys=True, separators=(",", ":")).encode()
                assert digest(canonical) == reference["behavior_sha256"]
                assert report["navigation"] == reference["navigation"]
                assert report["steps"] == reference["steps"] <= 1800
                assert not report["reservations"]["enabled"] and not report["traffic"]["enabled"]
                assert report["physics"] == "not_simulated"
                outcomes = summarize_outcomes(report["agents"])
                assert all(outcomes[k] == reference[k] for k in outcomes)
                codes = sorted({a["first_failure"]["code"] for a in report["agents"] if a["first_failure"]})
                assert codes == reference["failure_codes"]
                assert not codes or codes == ["stalled"]
                if args.audit:
                    checked = audit(report, scene)
                    assert checked["safety_passed"] and checked == reference["audit"]
                reports.append((group, platform, report["navigation"]))
    assert seen == set(entries) and not scenes
    assert len(reports) == 68
    for platform in ("windows", "linux"):
        matrix = [r for r in reports if r[:2] == ("replay", platform)]
        population = [r for r in reports if r[:2] == ("population", platform)]
        assert len(matrix) == 27 and sum(r[2] == "succeeded" for r in matrix) == 18
        assert len(population) == 7 and sum(r[2] == "succeeded" for r in population) == 1
    assert analysis["old_full_successes_preserved"] and not analysis["global_progress_qualified"]
    print(f"{len(seen)} payloads verified; 68 native captures; 34 matching OS pairs; 18/27 historical successes per OS")


if __name__ == "__main__":
    main()
