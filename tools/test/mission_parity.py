"""Compare bounded C++ and JNI Robot, calibration, regional handoff or planar control traces."""

import argparse
from dataclasses import dataclass
from itertools import zip_longest
import math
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
    "rgn-differential": ("variant sequence side left_e6 right_e6 yaw_e6 x_e6 z_e6 "
                         "vx_e6 vz_e6 released").split(),
    "rgn-discrete": [*FLIGHT_FIELDS[:3], "forward", "right", "turn", "launch", "landing",
                     "heading", *FLIGHT_FIELDS[3:-1], "support", "released"],
    "rgn-mixed": [*FLIGHT_FIELDS[:-1], "support", "model", "released"],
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


def validate_wheels(fields, previous):
    """Check encoder integration independently of the two SDK hosts."""
    variant, sequence, side, left, right, yaw, x, z, vx, vz, released = map(int, fields)
    if sequence == 1:
        if any((left, right, yaw, x, z, vx, vz, released)):
            raise ValueError("nonzero initial state")
        return
    _, _, _, a, b, angle, old_x, old_z, *_ = map(int, previous)
    if min(left, right) < 0 or max(left, right) > 600000:
        raise ValueError("wheel speed")
    if max(abs(a - left), abs(b - right)) > 150001:
        raise ValueError("wheel acceleration")
    # Distances and angles are in millionths. The track is half a metre.
    # Allow for quantization of four wheel readings and two headings.
    travel = (a + left + b + right) / 4
    turn = yaw - angle
    if abs(turn - (a + left - b - right)) > 3 or travel + 3 < 2 * abs(turn):
        raise ValueError("encoder turn or minimum radius")
    speed = (left + right) / 2
    if math.hypot(vx - speed * math.cos(yaw / 1e6), vz - speed * math.sin(yaw / 1e6)) > 2:
        raise ValueError("wheel velocity")
    half = turn / 2e6
    chord = travel * math.sin(half) / half if turn else travel
    mid = (angle + yaw) / 2e6
    if math.hypot(x - old_x - chord * math.cos(mid), z - old_z - chord * math.sin(mid)) > 3:
        raise ValueError("encoder position")
    # Check clearance independently at the reported instants. The hosts
    # additionally certify the continuous interval with enlarged sweep boxes.
    obstacle = 4 + .3 * (sequence - 1) if variant == 1 else -side * (.45 + .3 * (sequence - 17))
    if math.hypot(x / 1e6 - 2 * math.sqrt(3), z / 1e6 - obstacle) <= .7:
        raise ValueError("moving obstacle")
    if sequence == 33 and (any((left, right, yaw, z, vx, vz)) or x != 6928203 or released != 1):
        raise ValueError("unconfirmed stop")


def validate_reference(rows, family):
    """Reject the same incomplete fixture on both sides of a comparison."""
    def keys():
        if family == "rgn-differential":
            for variant, side in enumerate((0, -1, 1), 1):
                for sequence in range(1, 34):
                    yield (variant, sequence, side, int(sequence == 33))
        elif family == "rgn-discrete":
            # Five four-tick walks and an eight-tick flight with six phase entries.
            for variant in range(1, 5):
                ticks = 0
                for n in range(1, 35):
                    kind = 0 if n == 1 else 3 if n in (6, 11, 16, 21, 30) else 1
                    ticks += kind == 1
                    support = 1 if n <= 21 else 0 if n < 29 else 2
                    yield (variant, n, kind, int(n == 21), int(n == 29), ticks * 125000,
                           support, int(n == 34))
        elif family == "rgn-mixed":
            # 8 advances per second and one entry command per phase.
            # Both starts must acquire right support on the last descent sample.
            for variant, offset in ((1, 0), (2, 26)):
                for n in range(offset + 1, 70):
                    model = 1 if n <= 9 or n > 60 else 2 if 27 <= n <= 43 else 3
                    support = 1 if n <= 10 else 2 if n >= 60 else 0
                    kind = 0 if n == offset + 1 else 3 if n in (10, 27, 44, 61) else 1
                    yield (variant, n - offset, kind, support, model, int(n == 69))
        elif family in ("rgn-drone", "rgn-shared"):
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
    previous = None
    baseline = {}
    for index, key in enumerate(keys(), 1):
        parts = next(commands, "").split()
        if len(parts) != len(FIELDS[family]) + 1 or parts[0] != family:
            raise ValueError(f"{family} row {index}: missing or malformed reference")
        if family == "rgn-differential":
            observed = [*parts[1:4], parts[-1]]
            try:
                validate_wheels(parts[1:], previous)
            except ValueError as error:
                raise ValueError(f"{family} row {index}: {error}") from error
            previous = parts[1:]
        elif family == "rgn-discrete":
            variant, n = key[:2]
            observed = [*parts[1:4], *parts[7:9], parts[10], *parts[-2:]]
            if (not all(axis in ("-1", "0", "1") for axis in parts[4:7])
                    or (n == 1 and int(parts[9]) != 2 * (variant - 1))
                    or (n >= 15 and parts[9] != "2")
                    or (n == 25 and parts[12] != "1000000")
                    or (n == 34 and (parts[4:7] != ["0"] * 3 or parts[11:17] !=
                                     ["2000000", "0", "3000000", "0", "0", "0"]))):
                raise ValueError(f"{family} row {index}: invalid controls, arc or stop")
        elif family == "rgn-mixed":
            observed = [*parts[1:4], *parts[-3:]]
        elif family in ("rgn-drone", "rgn-shared"):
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


@dataclass(frozen=True)
class Fixture:
    suite: str
    case: str
    record: str
    family: str
    mode: str
    description: str


# Keep the command, binding and trace schema together for each paired fixture.
FIXTURES = {
    "differential": Fixture("differential-journey", "robot-differential", "rgn-differential",
                            "JniDifferentialJourney", "journey", "wheel commands and stops"),
    "discrete": Fixture("discrete-journey", "robot-discrete", "rgn-discrete", "JniDiscreteJourney",
                        "journey", "discrete controls, contacts and stops"),
    "mixed": Fixture("mixed-journey", "robot-mixed", "rgn-mixed", "JniMixedJourney",
                     "journey", "mixed terrain commands and contacts"),
    "shared-flight": Fixture("navigation-session", "robot-shared-flight", "rgn-shared", "JniDrone",
                             "shared", "shared-map commands and observations"),
    "drone": Fixture("navigation-session", "robot-drone", "rgn-drone", "JniDrone",
                     "ceiling", "drone commands and observations"),
    "calibration": Fixture("calibration", "validation", "rgn-calibration", "JniCalibration",
                           "validation", "calibration estimates and confidence levels"),
    "stream": Fixture("regional-movement", "robot-stream", "rgn-stream", "JniRegionalRobot",
                      "stream", "streamed routes and braking"),
    "regional": Fixture("regional-movement", "robot-parity", "rgn-regional", "JniRegionalRobot",
                        "parity", "regional commands and observations"),
    "controls": Fixture("planar-controls", "parity", "rgn-planar", "PlanarControls",
                        "tracking", "planar control decisions"),
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_mutually_exclusive_group()
    for name, fixture in FIXTURES.items():
        modes.add_argument("--" + name, action="store_const", const=fixture,
                           dest="fixture", help="compare " + fixture.description)
    modes.add_argument("--replay", action="store_true",
                       help="verify the nominal flight and four fault recordings in Java")
    for name in ("kernel-build", "java", "jni", "classes", "jar"):
        parser.add_argument("--" + name, type=Path, required=True)
    args = parser.parse_args()
    kernel = args.kernel_build.resolve(strict=True)
    fixture = args.fixture
    suite = fixture.suite if fixture else "navigation-session"
    case = fixture.case if fixture else "robot-parity"
    record = fixture.record if fixture else "rgn-mission"
    family = fixture.family if fixture else "JniMissionRobot"
    executable = kernel / (f"rgn.{suite}-contracts" + (".exe" if os.name == "nt" else ""))
    compiler = cached_path(kernel, "CMAKE_CXX_COMPILER")
    runtime = {**os.environ,
               "PATH": os.pathsep.join((str(compiler.parent), os.environ.get("PATH", "")))}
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
    if fixture:
        comparisons = [(fixture.family, trace(record, [*binding, fixture.mode]))]
    else:
        comparisons = [("C++ journey", trace(record, [executable, "robot-journey-parity"], runtime)),
                       ("Java mission", trace(record, [*binding, "journey"])),
                       ("Java journey", trace(record, [*binding, "standard"]))]
    for label, rows in comparisons:
        difference = first_divergence(native, rows)
        if difference is not None:
            print(f"{suite} vs {label}: {difference}", file=sys.stderr)
            return 1
    if fixture:
        print(f"{len(native)} matching {fixture.description} in C++ and Java")
    else:
        print(f"{len(native) - 1} matching commands and receipts in C++ and Java")
    return 0


if __name__ == "__main__":
    sys.exit(main())
