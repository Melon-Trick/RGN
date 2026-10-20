"""Replay the archived isolated fixtures against one complete, configured Linux SDK.

Build motion-prediction first. Extract evidence.tar.gz into an empty directory and
pass its inputs/ directory. No algorithm object is substituted or recompiled here.
"""
import argparse
import copy
import hashlib
import json
from pathlib import Path
import shlex
import shutil
import subprocess
import tempfile


def replay(inputs, build, output):
    root = Path(__file__).resolve().parents[4]
    inputs, build = inputs.resolve(), build.resolve()
    output.mkdir(parents=True, exist_ok=True)
    live = Path(tempfile.mkdtemp(prefix="run-", dir=output))
    data = json.loads((inputs / "cases.json").read_text())
    result = {"scope": __doc__, "stages": [], "rows": []}

    def run(name, command, cwd=None):
        process = subprocess.run(command, cwd=cwd, capture_output=True, timeout=240)
        (live / (name + ".log")).write_bytes(process.stdout + process.stderr)
        result["stages"].append({"name": name, "command": command, "exit": process.returncode})
        if process.returncode:
            raise RuntimeError(f"{name}: {process.returncode}; see {live}")
        return process.stdout

    try:
        for name in ("probe.cpp", "probe_fixture.h"):
            shutil.copyfile(inputs / name, live / name)
        entries = json.loads((build / "compile_commands.json").read_text())
        entry = next(e for e in entries if e["file"].endswith("/tools/editor/tests/report_tests.cpp"))
        command = shlex.split(entry["command"])
        command[1:1] = ["-I" + str(root / "native/internal"), "-I" + str(root / "tools/editor/src")]
        command[command.index("-c") + 1] = str(live / "probe.cpp")
        command[command.index("-o") + 1] = str(live / "probe.o")
        run("compile", command, entry["directory"])
        commands = run("commands", ["ninja", "-C", str(build), "-t", "commands", "rgn.editor-report"]).decode()
        command = next(shlex.split(line) for line in commands.splitlines()
                       if "-o tools/editor/rgn.editor-report " in line)
        if command[:2] == [":", "&&"]:
            command = command[2:]
        if command[-2:] == ["&&", ":"]:
            command = command[:-2]
        command[command.index("-o") + 1] = str(live / "probe")
        objects = [i for i, word in enumerate(command) if word.endswith(".o")]
        if len(objects) != 1:
            raise ValueError("Expected one native reporter entry object")
        command[objects[0]] = str(live / "probe.o")
        run("link", command, build)
        result["sdk_sha256"] = hashlib.sha256((build / "native/librgn_native.a").read_bytes()).hexdigest()
        for case in data:
            name = case["name"]
            scene = json.loads((inputs / case["scene"]).read_text())
            before = json.loads((inputs / case["reference"]).read_text())["results"]
            for mode in (0, 1):
                configured = copy.deepcopy(scene)
                for actor in configured["actors"]:
                    actor.setdefault("controller", {})["predictionMode"] = mode
                source = live / f"{name}-{mode}-scene.json"
                source.write_text(json.dumps(configured, indent=2) + "\n")
                destination = live / f"{name}-{mode}.json"
                run(f"{name}-{mode}", [str(live / "probe"), str(source),
                    str(inputs / case["capture"]), str(inputs / case["report"]), str(destination)])
                after = json.loads(destination.read_text())["results"]
                if mode == 0:
                    assert len(before) == len(after)
                    for old, new in zip(before, after):
                        physical = lambda row: json.dumps({k: v for k, v in row.items() if k != "work"}, sort_keys=True)
                        assert physical(old) == physical(new), (name, old["actor"])
                        assert old["work"].keys() == new["work"].keys()
                        assert all(new["work"][k] <= old["work"][k] for k in old["work"])
                row = {"case": name, "mode": mode, "trials": len(after),
                       "completed": [r["actor"] for r in after if r.get("schedule_status") == 0]}
                result["rows"].append(row)
                print(name, mode, len(row["completed"]), "/", row["trials"], flush=True)
        result["totals"] = {str(mode): sum(len(row["completed"]) for row in result["rows"]
                                          if row["mode"] == mode) for mode in (0, 1)}
        assert result["totals"] == {"0": 47, "1": 50}
        result["passed"] = True
    finally:
        (live / "qualification.json").write_text(json.dumps(result, indent=2) + "\n")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--inputs", type=Path, required=True)
    parser.add_argument("--build", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    replay(args.inputs, args.build, args.output)
