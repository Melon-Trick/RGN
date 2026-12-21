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


def arguments(description):
    parser = argparse.ArgumentParser(description=description)
    for name in ("kernel", "consumer", "classes", "jar", "jni", "jdk"):
        parser.add_argument("--" + name, type=Path, required=True)
    return parser


def clients(args, output):
    suffix = ".exe" if os.name == "nt" else ""
    kernel = args.kernel.resolve(strict=True)
    compiler = cached_path(kernel, "CMAKE_CXX_COMPILER")
    environment = {**os.environ,
                   "PATH": os.pathsep.join((str(compiler.parent), os.environ.get("PATH", "")))}
    java = args.jdk.resolve(strict=True) / "bin"
    cp = os.pathsep.join(str(p.resolve(strict=True)) for p in (args.jar, args.classes))
    subprocess.run([java / ("javac" + suffix), "-cp", cp, "-d", output,
                    HERE.parent / "examples/java/example/LocalJourney.java",
                    *sorted((HERE / "adapters/java/rgn").glob("*.java"))], check=True)
    return suffix, environment, [java / ("java" + suffix), "--enable-native-access=ALL-UNNAMED",
                                 "-cp", os.pathsep.join((output, cp))]


def main():
    args = arguments(__doc__).parse_args()
    with TemporaryDirectory() as output:
        suffix, environment, java = clients(args, output)
        run(args, suffix, environment, java)


def run(args, suffix, environment, java):
    record = "rgn-mixed"
    kernel = args.kernel.resolve(strict=True)
    executable = kernel / ("rgn.mixed-journey-contracts" + suffix)
    native = trace(record, [executable, "robot-mixed"], environment)
    validate_reference(native, record)
    subprocess.run(["ctest", "--test-dir", args.consumer, "-R", r"^dsl\.local\.",
                    "--no-tests=error", "--output-on-failure"], check=True, env=environment)
    client = trace(record, [*java, "-Xcheck:jni", "rgn.LocalJourneyContract",
                            args.jni.resolve(strict=True)], environment)
    # Compare nominal effects against the kernel oracle, then each fault
    # independently. A missing row must never shift into the next case.
    consumer = args.consumer / ("local_journey" + suffix)
    rows = [line for line in client if line.split()[1] in ("1", "2")]
    difference = first_divergence(native, rows)
    if difference is not None:
        raise ValueError(difference)
    observed = len(rows)
    for case, fault in ((11, "lost"), (12, "duplicate"), (13, "late"),
                        (14, "takeover"), (28, "callback")):
        expected = trace(record, [consumer, fault], environment)
        actual = [line for line in client if line.split()[1] == str(case)]
        if case != 14:
            # The same scene must produce every original effect exactly once.
            reference = [line.replace("rgn-mixed 1 ", f"rgn-mixed {case} ", 1)
                         for line in native if line.startswith("rgn-mixed 1 ")]
            if expected != reference:
                raise ValueError(f"{fault}: {first_divergence(reference, expected)}")
        elif len(expected) != 3:
            raise ValueError("Takeover must end immediately after braking")
        difference = first_divergence(expected, actual)
        if difference is not None:
            raise ValueError(f"{fault}: {difference}")
        observed += len(actual)
    if observed != len(client):
        raise ValueError("Unexpected effect outside the tested scenarios")
    print(f"PASS {len(native)} nominal and {observed - len(native)} fault effects across languages")


if __name__ == "__main__":
    main()
