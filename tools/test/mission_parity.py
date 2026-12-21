"""Compare bounded C++ and JNI Robot, calibration, regional handoff or planar control traces."""

import argparse
from itertools import zip_longest
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

from native_platform import cached_path


FLIGHT_FIELDS = ("variant sequence kind time_e6 x_e6 y_e6 z_e6 "
                 "vx_e6 vy_e6 vz_e6 released").split()
REGIONAL_FIELDS = ("windows kind sequence execution window permit observation time "
                   "position_x velocity_x support released").split()
FIELDS = {
    "rgn-drone": FLIGHT_FIELDS,
    "rgn-shared": FLIGHT_FIELDS,
    "rgn-calibration": ("scenario metric fitted checked outside mean_e6 mae_e6 "
                        "max_error_e6 confidence").split(),
    "rgn-mission": "kind sequence position_x_e6 time_e6 released".split(),
    "rgn-planar": "hz analog tick longitudinal_e9 lateral_e9 turn_rate_e9 retained".split(),
    "rgn-regional": REGIONAL_FIELDS,
    "rgn-stream": REGIONAL_FIELDS,
}


def first_divergence(reference, candidate):
    """Compare in order, without aligning a later observation to a different command."""
    # O(n) through the first different row, O(1) extra space for these fixed-width records.
    for index, (expected, actual) in enumerate(zip_longest(reference, candidate), 1):
        if expected == actual:
            continue
        if expected is None:
            return f"row {index}: unexpected record {actual!r}"
        if actual is None:
            return f"row {index}: missing record {expected!r}"
        left, right = expected.split(), actual.split()
        names = ["family", *FIELDS[left[0]]]
        for column, (want, got) in enumerate(zip_longest(left, right)):
            if want != got:
                field = names[column] if column < len(names) else "extra field"
                return f"row {index}, {field}: expected {want!r}, got {got!r}"
        return f"row {index}: different whitespace"
    return None


def validate_reference(rows, family):
    """Reject the same incomplete fixture on both sides of a comparison."""
    def keys():
        if family in ("rgn-drone", "rgn-shared"):
            # Each adjacent pair is light then cargo. The two negative cargo
            # journeys must have no commands. Both bodies return in reverse poll order.
            lengths = ((119, 231, 119, 0, 119, 0, 119, 231)
                       if family == "rgn-shared" else (119, 119, 119))
            for variant, count in enumerate(lengths, 1):
                for sequence in range(1, count + 1):
                    yield (variant, sequence, int(sequence == count))
        elif family == "rgn-calibration":
            for scenario in range(3):
                for metric in range(4):
                    yield (scenario, metric)
        elif family == "rgn-planar":
            for _ in range(3):
                for hz in (20, 40, 80):
                    for analog in (0, 1):
                        for tick in range(3 * hz):
                            yield (hz, analog, tick)
        elif family in ("rgn-regional", "rgn-stream"):
            routes = (((3, 27), (8, 72), (24, 216), (4, 11)) if family == "rgn-stream"
                      else ((1, 9), (2, 18), (3, 27)))
            for windows, length in routes:
                for sequence in range(1, length + 1):
                    kind = ("BEGIN" if sequence == 1 else
                            "INTERRUPT" if windows == 4 and sequence == length else
                            "TRANSITION" if sequence % 9 == 1 else "ADVANCE")
                    yield (windows, kind, sequence, int(sequence == length))
        else:
            for sequence in range(1, 19):
                yield (sequence, int(sequence == 18))

    commands = iter(rows)
    baseline = {}
    for index, key in enumerate(keys(), 1):
        parts = next(commands, "").split()
        if len(parts) != len(FIELDS[family]) + 1 or parts[0] != family:
            raise ValueError(f"{family} row {index}: missing or malformed reference")
        if family in ("rgn-drone", "rgn-shared"):
            observed = [parts[1], parts[2], parts[-1]]
            if family == "rgn-shared":
                variant, sequence, _ = key
                body = (variant - 1) % 2
                if variant <= 2:
                    baseline[body, sequence] = parts[3:]
                elif variant >= 5 and baseline[body, sequence] != parts[3:]:
                    raise ValueError(f"{family} row {index}: unrelated body or poll order changed flight")
        elif family == "rgn-calibration":
            observed = parts[1:3]
        elif family == "rgn-planar":
            observed = parts[1:4]
        elif family in ("rgn-regional", "rgn-stream"):
            observed = [*parts[1:4], parts[-1]]
        else:
            observed = [parts[2], parts[-1]]
        if observed != list(map(str, key)):
            raise ValueError(f"{family} row {index}: expected {key}, got {observed}")
    if family == "rgn-mission" and next(commands, None) != "rgn-mission DONE":
        raise ValueError("Missing mission completion")
    if next(commands, None) is not None:
        raise ValueError(f"Unexpected records after {family} completion")


def trace(family, command, environment=None):
    result = subprocess.run(command, env=environment, capture_output=True, text=True, timeout=60)
    if result.returncode or "WARNING in native method" in result.stdout + result.stderr:
        raise RuntimeError(result.stdout + result.stderr)
    prefix = family + " "
    return [line for line in result.stdout.splitlines() if line.startswith(prefix)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_mutually_exclusive_group()
    modes.add_argument("--shared-flight", action="store_true", help="compare two bodies on one map")
    modes.add_argument("--drone", action="store_true", help="compare low-ceiling flight effects")
    modes.add_argument("--calibration", action="store_true", help="compare held-out measurements")
    modes.add_argument("--replay", action="store_true", help="verify the nominal flight and four fault recordings in Java")
    modes.add_argument("--stream", action="store_true", help="compare streamed routes and braking")
    modes.add_argument("--regional", action="store_true", help="compare physical regional handoffs")
    modes.add_argument("--controls", action="store_true", help="compare planar drive decisions")
    for name in ("kernel-build", "java", "jni", "classes", "jar"):
        parser.add_argument("--" + name, type=Path, required=True)
    args = parser.parse_args()
    kernel = args.kernel_build.resolve(strict=True)
    regional = args.regional or args.stream
    suite = ("calibration" if args.calibration else "regional-movement" if regional else
             "planar-controls" if args.controls else "navigation-session")
    executable = kernel / (f"rgn.{suite}-contracts" + (".exe" if os.name == "nt" else ""))
    compiler = cached_path(kernel, "CMAKE_CXX_COMPILER")
    runtime = {**os.environ,
               "PATH": os.pathsep.join((str(compiler.parent), os.environ.get("PATH", "")))}
    case = "validation" if args.calibration else "parity" if args.controls else "robot-parity"
    record = ("rgn-calibration" if args.calibration else "rgn-planar" if args.controls else
              "rgn-regional" if regional else "rgn-mission")
    family = ("JniCalibration" if args.calibration else "JniRegionalRobot" if regional else
              "PlanarControls" if args.controls else "JniMissionRobot")
    if args.stream:
        case, record = "robot-stream", "rgn-stream"
    elif args.shared_flight:
        case, record, family = "robot-shared-flight", "rgn-shared", "JniDrone"
    elif args.drone:
        case, record, family = "robot-drone", "rgn-drone", "JniDrone"
    classpath = os.pathsep.join(str(path.resolve(strict=True)) for path in (args.classes, args.jar))
    binding = [args.java.resolve(strict=True), "--enable-native-access=ALL-UNNAMED", "-Xcheck:jni",
               "-cp", classpath, f"rgn.{family}Contract", args.jni.resolve(strict=True)]
    if args.replay:
        with TemporaryDirectory() as directory:
            flight = Path(directory) / "flight.rgn"
            for fault in ("", "lost", "stale", "refused", "takeover"):
                scenario = [fault] if fault else []
                trace(record, [executable, "robot-trace-export", flight, *scenario], runtime)
                trace(record, [executable, "robot-trace-replay", flight], runtime)
                trace(record, [*binding, "replay-native", flight, *scenario])
                print(f"{fault or 'nominal'} verified {flight.stat().st_size} bytes in C++ and Java")
        return 0
    native = trace(record, [executable.resolve(strict=True), case], runtime)
    validate_reference(native, record)
    if args.drone or args.shared_flight:
        mode = "shared" if args.shared_flight else "ceiling"
        comparisons = [("Java drone", trace(record, [*binding, mode]))]
    elif args.calibration:
        comparisons = [("Java calibration", trace(record, [*binding, "validation"]))]
    elif regional:
        comparisons = [("Java regional", trace(record, [*binding, "stream" if args.stream else "parity"]))]
    elif args.controls:
        comparisons = [("Java planar", trace(record, [*binding, "tracking"]))]
    else:
        comparisons = [("C++ journey", trace(record, [executable, "robot-journey-parity"], runtime)),
                       ("Java mission", trace(record, [*binding, "journey"])),
                       ("Java journey", trace(record, [*binding, "standard"]))]
    for label, rows in comparisons:
        difference = first_divergence(native, rows)
        if difference is not None:
            print(f"{suite} vs {label}: {difference}", file=sys.stderr)
            return 1
    if args.drone or args.shared_flight:
        print(f"{len(native)} matching drone commands and observations in C++ and Java")
    elif args.calibration:
        print(f"{len(native)} matching calibration estimates and confidence levels in C++ and Java")
    elif regional:
        print(f"{len(native)} matching regional commands and observations in C++ and Java")
    elif args.controls:
        print(f"{len(native)} matching planar control decisions in C++ and Java")
    else:
        print(f"{len(native) - 1} matching commands and receipts in C++ and Java")
    return 0


if __name__ == "__main__":
    sys.exit(main())
