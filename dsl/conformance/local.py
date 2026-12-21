"""Exercise the installed C++ consumer and the published Java surface on one physical scene."""
import argparse
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / "tools/test"))
from mission_parity import first_divergence, trace, validate_reference
from native_platform import cached_path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("kernel", "consumer", "classes", "jar", "jni", "jdk"):
        parser.add_argument("--" + name, type=Path, required=True)
    args = parser.parse_args()
    suffix = ".exe" if os.name == "nt" else ""
    record = "rgn-mixed"
    kernel = args.kernel.resolve(strict=True)
    compiler = cached_path(kernel, "CMAKE_CXX_COMPILER")
    environment = {**os.environ,
                   "PATH": os.pathsep.join((str(compiler.parent), os.environ.get("PATH", "")))}
    executable = kernel / ("rgn.mixed-journey-contracts" + suffix)
    native = trace(record, [executable, "robot-mixed"], environment)
    validate_reference(native, record)
    subprocess.run(["ctest", "--test-dir", args.consumer, "-R", r"^dsl\.local\.",
                    "--no-tests=error", "--output-on-failure"], check=True, env=environment)
    with TemporaryDirectory() as output:
        java = args.jdk.resolve(strict=True) / "bin"
        cp = os.pathsep.join(str(p.resolve(strict=True)) for p in (args.jar, args.classes))
        subprocess.run([java / ("javac" + suffix), "-cp", cp, "-d", output,
                        HERE.parent / "examples/java/example/LocalJourney.java",
                        HERE / "adapters/java/rgn/LocalJourneyContract.java"], check=True)
        client = trace(record, [java / ("java" + suffix), "--enable-native-access=ALL-UNNAMED",
                                "-Xcheck:jni", "-cp", os.pathsep.join((output, cp)),
                                "rgn.LocalJourneyContract", args.jni.resolve(strict=True)], environment)
        difference = first_divergence(native, client)
        if difference is not None:
            raise ValueError(difference)
        print(f"PASS {len(native)} cross-language effects with direct and DSL checks")


if __name__ == "__main__":
    main()
