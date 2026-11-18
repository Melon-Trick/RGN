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
    parser.add_argument("--case", action="append", choices=["forward", "roundtrip", "airborne", "interruption", "edited", "editing", "resumed"])
    parser.add_argument("--width", type=int, default=1200)
    parser.add_argument("--height", type=int, default=850)
    parser.add_argument("--domain", choices=["ground", "volume", "mixed"], default="ground")
    args = parser.parse_args()
    executable = args.executable.resolve(strict=True)
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=False)
    config_name = {"ground": "preview", "volume": "volume", "mixed": "mixed"}[args.domain]
    config = json.loads((Path(__file__).resolve().parents[1] / "config" / f"{config_name}.json").read_text())
    spawn = [a+b for a, b in zip(config["spawn"], config["origin"])]
    goal = [a+b for a, b in zip(config["goal"], config["origin"])]
    last = config["platforms"][-1] if args.domain == "ground" else None
    bottom_offset = (-min(box[0][1] for box in config["bodyParts"])
                     if "bodyParts" in config else config["bodyHalf"][1])
    edited_goal = [(last[0][0]+last[1][0])/2+config["origin"][0],
                   last[1][1]+bottom_offset+config["origin"][1],
                   (last[0][2]+last[1][2])/2+config["origin"][2]] if last else goal
    results = []
    cases = [("forward", "forward", 240, "arrived"),
             ("roundtrip", "roundtrip", 400, "arrived"),
             ("airborne", "forward", 80, "executing"),
             ("interruption", "interrupt", 160, "stopped"),
             ("edited", "edit", 400, "arrived"),
             ("editing", "edit", 80, "stopping")]
    if args.domain == "volume":
        cases = [("forward", "forward", 700, "arrived"), ("roundtrip", "roundtrip", 1200, "arrived"),
                 ("airborne", "forward", 80, "executing"), ("interruption", "interrupt", 160, "stopped"),
                 ("edited", "edit", 400, "arrived")]
        if args.case and "editing" in args.case:
            parser.error("Volume pending-publication timing is verified by native tests; no fixed-frame capture for that transient state")
    if args.domain == "mixed":
        cases = [case for case in cases if case[0] != "editing"]
        cases.append(("resumed", "resume", 400, "arrived"))
        if args.case and "editing" in args.case:
            parser.error("Mixed publication timing is verified by the native tests")
    elif args.case and "resumed" in args.case:
        parser.error("Airborne recovery is a mixed Studio scenario")
    if args.case:
        cases = [case for case in cases if case[0] in args.case]
    for name, scenario, frames, expected in cases:
        directory = output / name
        directory.mkdir()
        options = ["--domain", args.domain, "--width", str(args.width), "--height", str(args.height), "--frames", str(frames),
                   "--scenario", scenario, "--simulation-delta", "0.05", "--capture", "frame.ppm"]
        run = subprocess.run([str(executable), *options], cwd=directory, stdout=subprocess.PIPE,
                             stderr=subprocess.STDOUT, text=True, encoding="utf-8", errors="replace", timeout=args.timeout)
        (directory / "run.log").write_text(run.stdout, encoding="utf-8")
        assert run.returncode == 0, (name, run.returncode, run.stdout)
        matches = re.findall(r"RGN Journey: phase=(\w+) time=(\S+) position=([^ ]+) owner=(\w+) nav=(\d+) host=(\d+) velocity=(\S+)", run.stdout)
        assert len(matches) == 1, (name, run.stdout)
        phase, time, position, owner, nav, physical, velocity = matches[0]
        velocity = [float(n) for n in velocity.split(",")]
        time = float(time)
        position = [float(n) for n in position.split(",")]
        assert phase == expected and time > 0 and int(nav) > 0 and int(physical) > 0, (name, matches)
        if name in ("forward", "roundtrip", "edited", "resumed"):
            destination = goal if name in ("forward", "resumed") else edited_goal if name == "edited" else spawn
            assert owner == "free" and all(abs(a-b) <= 1e-7 for a, b in zip(position, destination)), (name, matches)
            assert velocity == [0, 0, 0], (name, velocity)
            if name == "edited":
                assert "RGN Edit: phase=published revision=2 issue=0 replanned=yes" in run.stdout, run.stdout
            if name == "resumed":
                held = re.search(r"RGN Resume: time=(\S+) position=([^\s]+)", run.stdout)
                assert held and 0 < float(held[1]) < time, run.stdout
                held_y = float(held[2].split(",")[1])
                assert spawn[1] < held_y < config["origin"][1] + config["volumeBounds"][0][1], run.stdout
        elif name in ("airborne", "editing"):
            assert owner == "held" and (args.domain == "volume" or position[1] > spawn[1]), (name, matches)
            if name == "editing":
                assert "RGN Edit: phase=pending revision=1 issue=0 replanned=no" in run.stdout, run.stdout
        else:
            assert owner == "free" and velocity == [0, 0, 0] and position != goal, (name, matches)
            if args.domain == "ground":
                assert abs(position[1]-spawn[1]) <= 1e-7, (name, matches)
        assert f"RGN Studio: frames={frames}" in run.stdout
        assert {p.name for p in directory.iterdir()} == {"run.log", "frame.ppm"}, name
        results.append({"case": name, "arguments": options, "phase": phase, "time": time,
                        "position": position, "velocity": velocity, "owner": owner, "navigation_work": int(nav), "physical_work": int(physical)})
    times = {case["case"]: case["time"] for case in results}
    if "forward" in times and "roundtrip" in times:
        assert times["roundtrip"] > times["forward"]
    (output / "summary.json").write_text(json.dumps({"binary_sha256": hashlib.sha256(executable.read_bytes()).hexdigest(),
        "scope": "real desktop journeys with observed arrival, interruption, scene publication or explicit airborne recovery according to the selected cases",
        "domain": args.domain, "cases": results}, indent=2)+"\n", encoding="utf-8")
    print(f"PASS {len(results)} real Studio scenarios; inspect captures before claiming visual qualification")


if __name__ == "__main__":
    main()
