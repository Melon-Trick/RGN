"""Diagnostic continuation preserves progress failures, safety refusals and step budgets."""
import argparse
import copy
import json
import subprocess
import sys
import tempfile
from pathlib import Path

from crowd_audit import audit

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from campaign.outcomes import summarize_outcomes


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix="run-", dir=args.output))
    source = Path(__file__).parents[1] / "examples/campaign/warehouse-chicanes.json"
    scene = json.loads(source.read_text(encoding="utf-8"))
    scene["actors"][0]["profile"]["height"] = 2 * scene["actors"][0]["profile"]["radius"]
    # Deliberately earlier than the first distance checkpoint. This fixture must
    # fail its original progress contract even though its supported route completes.
    scene["actors"][0]["controller"] = {
        "progress": {"stallTimeoutSeconds": .01, "minimumProgressDistance": .1}}
    results = []

    def run(name, value, steps, *options):
        folder = work / name
        folder.mkdir()
        configured = folder / "scene.json"
        configured.write_text(json.dumps(value), encoding="utf-8")
        report = folder / "report.json"
        command = [str(args.executable.resolve()), str(configured.resolve()),
                   str(report.resolve()), str(steps), *options]
        completed = subprocess.run(command, capture_output=True, timeout=60, check=False)
        (folder / "run.log").write_bytes(completed.stdout + completed.stderr)
        data = json.loads(report.read_text(encoding="utf-8")) if report.exists() else None
        results.append({"case": name, "exit": completed.returncode, "command": command})
        return completed.returncode, data

    exit_code, stopped = run("ordinary", scene, 18000)
    assert exit_code == 1 and stopped["navigation"] == "failed"
    assert stopped["agents"][0]["first_failure"]["code"] == "stalled"
    assert not stopped["agents"][0]["terminal_observed"]
    assert summarize_outcomes(stopped["agents"]) == {
        "arrived": 0, "observed_terminals": 0, "terminal_without_arrival": 0, "nonterminal": 1}
    exit_code, observed = run("observed", scene, 18000, "--observe-stalls")
    assert exit_code == 1 and observed["navigation"] == "failed"
    assert observed["verdict"] == "failed" and observed["agents"][0]["arrival_s"] is None
    assert observed["agents"][0]["terminal_observed"]
    assert summarize_outcomes(observed["agents"]) == {
        "arrived": 0, "observed_terminals": 1, "terminal_without_arrival": 1, "nonterminal": 0}
    assert observed["agents"][0]["first_failure"] == stopped["agents"][0]["first_failure"]
    assert observed["agents"][0]["trail"][:stopped["steps"] + 1] == stopped["agents"][0]["trail"]
    assert audit(observed, scene)["safety_passed"]

    limit = stopped["steps"] + 2
    exit_code, bounded = run("bounded", scene, limit, "--observe-stalls", "--debug")
    assert exit_code == 1 and bounded["steps"] == limit
    assert bounded["agents"][0]["first_failure"] == stopped["agents"][0]["first_failure"]
    assert not bounded["agents"][0]["terminal_observed"]

    overlapping = copy.deepcopy(scene)
    overlapping["actors"].append(copy.deepcopy(overlapping["actors"][0]))
    exit_code, rejected = run("body-refusal", overlapping, 18000, "--observe-stalls")
    assert exit_code == 1 and rejected["steps"] == 0
    assert rejected["navigation"] == "failed"
    assert any(a["body_failed"] for a in rejected["agents"])
    for options in (("--unknown",), ("--observe-stalls", "--observe-stalls")):
        exit_code, invalid = run("invalid-" + str(len(results)), scene, 2, *options)
        assert exit_code == 2 and invalid is None
    (work / "summary.json").write_text(json.dumps(results, indent=2) + "\n", encoding="utf-8")
    print("Stall observation: verdict, prefix, safety and work limits preserved")


if __name__ == "__main__":
    main()
