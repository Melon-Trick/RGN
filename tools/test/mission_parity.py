"""Compare bounded C++ and JNI Robot command and receipt traces."""

import argparse
import difflib
import os
from pathlib import Path
import subprocess
import sys

from native_platform import cached_path


def trace(command, environment=None):
    result = subprocess.run(command, env=environment, capture_output=True, text=True, timeout=60)
    if result.returncode or "WARNING in native method" in result.stdout + result.stderr:
        raise RuntimeError(result.stdout + result.stderr)
    rows = [line for line in result.stdout.splitlines() if line.startswith("rgn-mission ")]
    if not 2 <= len(rows) <= 65 or rows[-1] != "rgn-mission DONE":
        raise RuntimeError("Missing bounded mission trace\n" + result.stdout + result.stderr)
    return rows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("kernel-build", "java", "jni", "classes", "jar"):
        parser.add_argument("--" + name, type=Path, required=True)
    args = parser.parse_args()
    kernel = args.kernel_build.resolve(strict=True)
    executable = kernel / ("rgn.navigation-session-contracts" + (".exe" if os.name == "nt" else ""))
    compiler = cached_path(kernel, "CMAKE_CXX_COMPILER")
    runtime = {**os.environ,
               "PATH": os.pathsep.join((str(compiler.parent), os.environ.get("PATH", "")))}
    native = trace([executable.resolve(strict=True), "robot-parity"], runtime)
    journey = trace([executable, "robot-journey-parity"], runtime)
    if native != journey:
        sys.stderr.writelines(difflib.unified_diff(
            [row + "\n" for row in native], [row + "\n" for row in journey],
            "C++ mission", "C++ journey"))
        return 1
    classpath = os.pathsep.join(str(path.resolve(strict=True)) for path in (args.classes, args.jar))
    java = trace([args.java.resolve(strict=True), "--enable-native-access=ALL-UNNAMED", "-Xcheck:jni",
                  "-cp", classpath, "rgn.JniMissionRobotContract", args.jni.resolve(strict=True),
                  "journey"])
    if native != java:
        sys.stderr.writelines(difflib.unified_diff(
            [row + "\n" for row in native], [row + "\n" for row in java], "C++", "Java"))
        return 1
    print(f"{len(native) - 1} commandes et reçus avec la même trace C++ et Java")
    return 0


if __name__ == "__main__":
    sys.exit(main())
