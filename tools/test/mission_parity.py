"""Compare bounded C++ and JNI Robot, regional handoff or planar control traces."""

import argparse
import difflib
import os
from pathlib import Path
import subprocess
import sys

from native_platform import cached_path


def trace(command, environment=None, *, controls=False, regional=False):
    result = subprocess.run(command, env=environment, capture_output=True, text=True, timeout=60)
    if result.returncode or "WARNING in native method" in result.stdout + result.stderr:
        raise RuntimeError(result.stdout + result.stderr)
    prefix = "rgn-planar " if controls else "rgn-regional " if regional else "rgn-mission "
    rows = [line for line in result.stdout.splitlines() if line.startswith(prefix)]
    if controls:
        if len(rows) != 3 * 2 * 3 * sum((20, 40, 80)):
            raise RuntimeError(f"Incomplete planar control trace ({len(rows)} rows)")
    elif regional:
        for windows in (1, 2, 3):
            commands = [row for row in rows if row.startswith(f"rgn-regional {windows} ")]
            if len(commands) != 9 * windows or commands[-1].split()[-1] != "1":
                raise RuntimeError(f"Incomplete regional trace for {windows} windows")
        if len(rows) != 54:
            raise RuntimeError("Unexpected regional trace length")
    elif not 2 <= len(rows) <= 65 or rows[-1] != "rgn-mission DONE":
        raise RuntimeError("Missing bounded mission trace\n" + result.stdout + result.stderr)
    return rows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_mutually_exclusive_group()
    modes.add_argument("--regional", action="store_true", help="compare physical regional handoffs")
    modes.add_argument("--controls", action="store_true", help="compare planar drive decisions")
    for name in ("kernel-build", "java", "jni", "classes", "jar"):
        parser.add_argument("--" + name, type=Path, required=True)
    args = parser.parse_args()
    kernel = args.kernel_build.resolve(strict=True)
    suite = ("regional-movement" if args.regional else
             "planar-controls" if args.controls else "navigation-session")
    executable = kernel / (f"rgn.{suite}-contracts" + (".exe" if os.name == "nt" else ""))
    compiler = cached_path(kernel, "CMAKE_CXX_COMPILER")
    runtime = {**os.environ,
               "PATH": os.pathsep.join((str(compiler.parent), os.environ.get("PATH", "")))}
    case = "parity" if args.controls else "robot-parity"
    native = trace([executable.resolve(strict=True), case], runtime, controls=args.controls,
                   regional=args.regional)
    family = ("JniRegionalRobot" if args.regional else
              "PlanarControls" if args.controls else "JniMissionRobot")
    classpath = os.pathsep.join(str(path.resolve(strict=True)) for path in (args.classes, args.jar))
    binding = [args.java.resolve(strict=True), "--enable-native-access=ALL-UNNAMED", "-Xcheck:jni",
               "-cp", classpath, f"rgn.{family}Contract", args.jni.resolve(strict=True)]
    if args.regional:
        comparisons = [("Java regional", trace([*binding, "parity"], regional=True))]
    elif args.controls:
        comparisons = [("Java planar", trace([*binding, "tracking"], controls=True))]
    else:
        comparisons = [("C++ journey", trace([executable, "robot-journey-parity"], runtime)),
                       ("Java mission", trace([*binding, "journey"])),
                       ("Java journey", trace([*binding, "standard"]))]
    for label, rows in comparisons:
        if native != rows:
            sys.stderr.writelines(difflib.unified_diff(
                [row + "\n" for row in native], [row + "\n" for row in rows], suite, label))
            return 1
    if args.regional:
        print(f"{len(native)} matching regional commands and observations in C++ and Java")
    elif args.controls:
        print(f"{len(native)} matching planar control decisions in C++ and Java")
    else:
        print(f"{len(native) - 1} matching commands and receipts in C++ and Java")
    return 0


if __name__ == "__main__":
    sys.exit(main())
