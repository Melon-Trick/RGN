"""Verify the current complete red inventory and its dated source reconciliation."""
from pathlib import Path
import argparse
import collections
import hashlib
import json
import re
import zipfile

parser = argparse.ArgumentParser()
parser.add_argument("--check-source", action="store_true")
args = parser.parse_args()
base = Path(__file__).resolve().parent
repo = base.parents[3]
digest = lambda data: hashlib.sha256(data).hexdigest()
q = json.loads((base / "qualification.json").read_text(encoding="utf-8"))
assert q["inventory_complete"] and not q["lint_passed"] and len(q["categories"]) == 4
assert digest((base / "evidence.zip").read_bytes()) == q["evidence_sha256"]
with zipfile.ZipFile(base / "evidence.zip") as archive:
    records = json.loads(archive.read("archive-manifest.json"))
    assert set(archive.namelist()) == set(records) | {"archive-manifest.json"}
    for name, row in records.items():
        data = archive.read(name)
        assert len(data) == row["bytes"] and digest(data) == row["sha256"]
    manifest = json.loads(archive.read("manifest.json"))
    summary = json.loads(archive.read("summary.json"))
    rows = [json.loads(line) for line in archive.read("results.jsonl").decode().splitlines()]
    assert len(rows) == len({r["source"] for r in rows}) == q["total"] == 814
    assert set(manifest["sources"]) == {r["source"] for r in rows}
    assert sum(r["commands"] for r in manifest["sources"].values()) == q["commands"] == 843
    assert sum(r["exit_code"] == 0 for r in rows) == q["passed_files"] == 749
    assert sum(r["exit_code"] != 0 for r in rows) == q["failed_files"] == 65
    assert not summary["changed_sources"] and not any(r["timeout"] for r in rows)
    assert digest(archive.read("config.yaml")) == manifest["config_sha256"]
    assert digest(archive.read("compile_commands.json")) == manifest["database_sha256"]
    unique = {}
    for row in rows:
        raw = archive.read("logs/%04d.txt" % row["index"]).decode(errors="replace")
        observed = []
        # The immutable database is under build/Linux/editor-headless: recover its
        # exact repository prefix from each recorded absolute source invocation.
        absolute = row["command"][1]
        prefix = absolute[: -len(row["source"])]
        for line in raw.splitlines():
            match = re.match(r"(.+):(\d+):(\d+): (warning|error): (.+)", line)
            if match:
                observed.append({"file": match[1].removeprefix(prefix), "line": int(match[2]),
                                 "column": int(match[3]), "severity": match[4], "message": match[5]})
        assert observed == row["diagnostics"]
        unique.update({json.dumps(d, sort_keys=True): d for d in observed})
    assert len(unique) == q["unique_diagnostics"] == 206
    assert set(unique) == {json.dumps(d, sort_keys=True) for d in summary["unique_diagnostics"]}
    rules = collections.Counter(d["message"].rsplit("[", 1)[-1].rstrip("]") for d in unique.values())
    assert dict(rules) == q["diagnostics_by_rule"]
    findings = json.loads(archive.read("findings.json"))["failed_files"]
    assert {r["source"] for r in findings} == {r["source"] for r in rows if r["exit_code"] != 0}
    assert sum(r["kind"] == "production" for r in findings) == q["production_failed_files"] == 26
    assert sum(r["kind"] == "fixture" for r in findings) == q["fixture_failed_files"] == 39
    policies = json.loads(archive.read("recipe-policies.json"))
    assert {r["source"] for r in policies} == set(manifest["sources"])
    assert sum(r["recipe_count"] for r in policies) == 843
    assert len(summary["not_configured"]) == len(q["not_configured"]) == 11
    assert summary["not_configured"] == q["not_configured"]
    historical = json.loads(archive.read("historical-reconciliation.json"))
    assert len(historical) == 21
    assert dict(collections.Counter(r["status"] for r in historical)) == q["historical_statuses"]
    reconciliation = json.loads(archive.read("reconciliation.json"))
    previous_base = base.parent / "native-static-inventory-20261024"
    previous_q = json.loads((previous_base / "qualification.json").read_text(encoding="utf-8"))
    previous_data = (previous_base / "evidence.zip").read_bytes()
    assert digest(previous_data) == previous_q["evidence_sha256"]
    with zipfile.ZipFile(previous_base / "evidence.zip") as old:
        old_rows = {r["source"]: r for r in (json.loads(line) for line in old.read("results.jsonl").decode().splitlines())}
        old_manifest = json.loads(old.read("manifest.json"))
    new_rows = {r["source"]: r for r in rows}
    common = set(old_rows) & set(new_rows)
    assert len(common) == len(reconciliation["common"]) == q["common_scope"]["files"] == 800
    assert set(reconciliation["added"]) == set(new_rows) - set(old_rows)
    assert {r["source"] for r in reconciliation["removed"]} == set(old_rows) - set(new_rows)
    for row in reconciliation["common"]:
        before, after = old_rows[row["source"]], new_rows[row["source"]]
        assert row["before_exit"] == before["exit_code"] and row["after_exit"] == after["exit_code"]
        assert row["before_diagnostics"] == len(before["diagnostics"])
        assert row["after_diagnostics"] == len(after["diagnostics"])
    assert old_manifest["tool"] == manifest["tool"]
    assert old_manifest["config_sha256"] == manifest["config_sha256"]
    transitions = collections.Counter((r["before_exit"] == 0, r["after_exit"] == 0) for r in reconciliation["common"])
    assert transitions == {(True, True): 675, (False, True): 60, (False, False): 64, (True, False): 1}
    if args.check_source:
        for name, expected in manifest["fingerprints"].items():
            assert digest((repo / name).read_bytes()) == expected
        assert digest((repo / ".clang-tidy").read_bytes()) == manifest["config_sha256"]
        assert digest((repo / "build/Linux/editor-headless/compile_commands.json").read_bytes()) == manifest["database_sha256"]
feedback_path = base/q["documentation_feedback"]["path"]
assert digest(feedback_path.read_bytes()) == q["documentation_feedback"]["sha256"]
feedback = json.loads(feedback_path.read_text(encoding="utf-8"))
assert feedback["passed"] and feedback["selection"]["tests"] == []
assert feedback["selection"]["targets"] == []
assert {r["name"] for r in feedback["stages"]} == {"diff","revision"}
assert all(r["passed"] for r in feedback["stages"])
with zipfile.ZipFile(base/"evidence.zip") as retained:
    expected = {name:{"name":name,"bytes":retained.getinfo(name).file_size,
                      "sha256":digest(retained.read(name))} for name in retained.namelist()}
    originals = {"manifest.json","results.jsonl","summary.json","compile_commands.json","config.yaml"} | {n for n in expected if n.startswith("logs/")}
    for host,count in (("windows",2),("linux",1)):
        receipt = json.loads((base/("retirement-"+host+".json")).read_text(encoding="utf-8"))
        assert receipt["evidence_sha256"] == q["evidence_sha256"]
        assert len(receipt["directories"]) == count and all(r["removed"] for r in receipt["directories"])
        for row in receipt["directories"]:
            names = originals if row["kind"] == "originals" else set(expected)
            ordered = [expected[name] for name in sorted(names)]
            assert len(ordered) == row["files"] and sum(r["bytes"] for r in ordered) == row["bytes"]
            assert digest(json.dumps(ordered,sort_keys=True,separators=(",",":")).encode()) == row["inventory_sha256"]
        assert sum(r["files"] for r in receipt["directories"]) == receipt["removed_files"]
        assert sum(r["bytes"] for r in receipt["directories"]) == receipt["removed_bytes"]
assert q["timeouts"] == 0 and q["source_changes"] == []
print("Inventory verified:814files/843recipes,749pass/65fail,206diagnostics; global lint remains open")
