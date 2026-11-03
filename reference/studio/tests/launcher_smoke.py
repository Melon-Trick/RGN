#!/usr/bin/env python3
"""Launch the real editor, including captures; requires a desktop/WSLg session."""

import argparse
import hashlib
import json
import os
import shutil
import subprocess
import tempfile
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-directory", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--powershell", default="powershell.exe")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[3]
    editor = root / "modules/rgn-studio"
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    build = args.build_directory.resolve()
    windows = os.name == "nt"
    prefix = ([args.powershell, "-NoProfile", "-ExecutionPolicy", "Bypass", "-File",
               str(editor / "run.ps1")] if windows else [str(editor / "run.sh")])
    results = []
    with tempfile.TemporaryDirectory(prefix="launcher scenes ", dir=output) as scratch:
        scene = Path(scratch) / "imported scene.json"
        shutil.copyfile(editor / "tests/fixtures/imported-plane.json", scene)
        for name, cwd, skip, selected_build, imported in (
            ("build", root, False, build, False),
            ("skip build", editor, True, build, True),
            ("missing build", editor, True, Path(scratch) / "absent build", False),
        ):
            capture = output / f"{name}.ppm"
            capture.unlink(missing_ok=True)
            command = prefix.copy()
            environment = os.environ.copy()
            # Exercise relative paths from both caller directories, including spaces.
            relative_build = os.path.relpath(selected_build, cwd)
            if windows:
                command += ["-BuildDirectory", relative_build]
                if skip:
                    command += ["-SkipBuild"]
            else:
                environment["RGN_EDITOR_BUILD_DIR"] = relative_build
                if skip:
                    command += ["--skip-build"]
            if imported:
                command += [os.path.relpath(scene, cwd)]
            command += ["--capture", os.path.relpath(capture, cwd)]
            with (output / f"{name}.log").open("wb") as log:
                completed = subprocess.run(command, cwd=cwd, env=environment,
                                           stdout=log, stderr=subprocess.STDOUT, timeout=600,
                                           check=False)
            result = {"name": name, "command": command, "cwd": str(cwd),
                      "returncode": completed.returncode}
            if name == "missing build":
                result["passed"] = (completed.returncode != 0 and not capture.exists()
                    and b"Editor executable not found" in (output / f"{name}.log").read_bytes())
            else:
                data = capture.read_bytes() if capture.exists() else b""
                header = data.split(b"\n", 3)
                valid = len(header) == 4 and header[0] == b"P6" and header[2] == b"255"
                if valid:
                    width, height = map(int, header[1].split())
                    valid = (width > 0 and height > 0 and len(header[3]) == width * height * 3
                             and len(set(header[3])) > 16)
                    result["dimensions"] = [width, height]
                result["passed"] = completed.returncode == 0 and valid
                result["capture_sha256"] = hashlib.sha256(data).hexdigest()
            results.append(result)
            print(f"{name}: {'PASS' if result['passed'] else 'FAIL'}", flush=True)
    (output / "summary.json").write_text(json.dumps(results, indent=2) + "\n", encoding="utf-8")
    return 0 if all(result["passed"] for result in results) else 1


if __name__ == "__main__":
    raise SystemExit(main())
