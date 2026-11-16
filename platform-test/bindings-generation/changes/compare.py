"""Compare the Java and Rust executions of the same native change-set fixture."""
import argparse
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parent


def result(command, environment=None):
    run = subprocess.run(command, env=environment, capture_output=True, text=True, timeout=60)
    if run.returncode or "WARNING in native method" in run.stdout + run.stderr:
        raise RuntimeError(run.stdout + run.stderr)
    lines = [line for line in run.stdout.splitlines() if line.startswith("changes-parity ")]
    if len(lines) != 1:
        raise RuntimeError("Expected exactly one parity result: " + run.stdout)
    return lines[0]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--java", type=Path, required=True)
    parser.add_argument("--jar", type=Path, required=True)
    parser.add_argument("--jni", type=Path, required=True)
    parser.add_argument("--rust", type=Path, required=True)
    args = parser.parse_args()
    fixture = ROOT.parent / "java/rgn/generated/probe/SearchChangeParity.java"
    java = result([args.java, "-Xcheck:jni", "--enable-native-access=ALL-UNNAMED",
                   "-cp", args.jar, fixture, args.jni.resolve()])
    rust = args.rust.resolve()
    environment = dict(os.environ)
    variable = {"win32": "PATH", "darwin": "DYLD_LIBRARY_PATH"}.get(sys.platform, "LD_LIBRARY_PATH")
    environment[variable] = os.pathsep.join(filter(None, (str(rust.parent), environment.get(variable))))
    native = result([rust, "--exact", "parity", "--nocapture"], environment)
    if native != java:
        raise RuntimeError(f"Java/Rust mismatch\n{java}\n{native}")
    print(java)


if __name__ == "__main__":
    main()
