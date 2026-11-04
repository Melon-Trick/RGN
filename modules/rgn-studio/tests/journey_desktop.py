"""Opt-in real Studio scenarios; no window automation or predicted-position replay."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--executable", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--timeout", type=float, default=40)
    args = parser.parse_args()
    executable = args.executable.resolve(strict=True)
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=False)
    config = json.loads((Path(__file__).resolve().parents[1] / "config/preview.json").read_text())
    spawn = [a+b for a, b in zip(config["spawn"], config["origin"])]
    goal = [a+b for a, b in zip(config["goal"], config["origin"])]
    results = []
    cases = [("forward", "forward", 240, "arrived"),
             ("roundtrip", "roundtrip", 400, "arrived"),
             ("airborne", "forward", 80, "executing"),
             ("interruption", "interrupt", 160, "stopped")]
    for name, scenario, frames, expected in cases:
        directory = output / name
        directory.mkdir()
        options = ["--width", "1200", "--height", "850", "--frames", str(frames),
                   "--scenario", scenario, "--simulation-delta", "0.05", "--capture", "frame.ppm"]
        run = subprocess.run([str(executable), *options], cwd=directory, stdout=subprocess.PIPE,
                             stderr=subprocess.STDOUT, text=True, encoding="utf-8", errors="replace", timeout=args.timeout)
        (directory / "run.log").write_text(run.stdout, encoding="utf-8")
        assert run.returncode == 0, (name, run.returncode, run.stdout)
        matches = re.findall(r"RGN Journey: phase=(\w+) time=(\S+) position=([^ ]+) owner=(\w+) nav=(\d+) host=(\d+)", run.stdout)
        assert len(matches) == 1, (name, run.stdout)
        phase, time, position, owner, nav, physical = matches[0]
        time = float(time)
        position = [float(n) for n in position.split(",")]
        assert phase == expected and time > 0 and int(nav) > 0 and int(physical) > 0, (name, matches)
        if name in ("forward", "roundtrip"):
            destination = goal if name == "forward" else spawn
            assert owner == "free" and all(abs(a-b) <= 1e-7 for a, b in zip(position, destination)), (name, matches)
        elif name == "airborne":
            assert owner == "held" and position[1] > spawn[1], (name, matches)
        else:
            assert owner == "free" and abs(position[1]-spawn[1]) <= 1e-7 and position != goal, (name, matches)
        assert f"RGN Studio: frames={frames}" in run.stdout
        assert {p.name for p in directory.iterdir()} == {"run.log", "frame.ppm"}, name
        results.append({"case": name, "arguments": options, "phase": phase, "time": time,
                        "position": position, "owner": owner, "navigation_work": int(nav), "physical_work": int(physical)})
    assert results[1]["time"] > results[0]["time"]
    (output / "summary.json").write_text(json.dumps({"binary_sha256": hashlib.sha256(executable.read_bytes()).hexdigest(),
        "scope": "real desktop forward/return, airborne observation, finite physical interruption; no edits qualified",
        "cases": results}, indent=2)+"\n", encoding="utf-8")
    print("PASS 4 real Studio scenarios; inspect captures before claiming visual qualification")


if __name__ == "__main__":
    main()
