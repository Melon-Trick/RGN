"""Time direct and DSL clients in alternating process pairs on the mixed platform journey."""
import math
from statistics import median, pvariance
import subprocess
from tempfile import TemporaryDirectory

from local import arguments, clients


def samples(command, environment, count, native):
    data = subprocess.check_output(command, env=environment, text=True, timeout=180)
    rows = []
    for line in data.splitlines():
        if line.startswith("sample "):
            fields = line.split()
            # C++ emits microseconds, Java nanoseconds. Both end with
            # planning work, source bytes, validation calls and effect count.
            times = tuple(float(v) / (1000 if native else 1_000_000) for v in fields[3:6])
            values = tuple(map(int, fields[6:12]))
            if not (0 < times[0] <= times[1] <= times[2] and values[-1] == 69):
                raise ValueError(f"Invalid observation: {line}")
            rows.append(times + values)
    if len(rows) != count:
        raise ValueError(f"Expected {count} observations, got {len(rows)}")
    return rows


def summary(values):
    ordered = sorted(values)
    def percentile(p):
        return ordered[math.ceil(p * len(ordered)) - 1]
    return "/".join(f"{n:.4f}" for n in
                    (median(values), percentile(.95), percentile(.99), pvariance(values)))


def measure(language, program, args, environment):
    modes = ("direct", "dsl")
    hot = {mode: [] for mode in modes}
    cold = {mode: [] for mode in modes}
    count = args.warmup + args.rounds
    for pair in range(args.pairs):
        for mode in (modes if pair % 2 == 0 else modes[::-1]):
            rows = samples([*program, mode, str(count)], environment, count, language == "cpp")
            cold[mode].append(rows[0][2])
            hot[mode].extend(rows[args.warmup:])
    counters = {row[5:] for rows in hot.values() for row in rows}
    if len(counters) != 1:
        raise ValueError(f"{language} work or validation mismatch: {counters}")
    for mode in modes:
        columns = list(zip(*hot[mode]))
        print(language, mode, "warm", len(hot[mode]), "first-run median ms", round(median(cold[mode]), 4),
              "command/motion/end (median,p95,p99,var)", *(summary(c) for c in columns[:3]),
              "allocations/peak" if language == "cpp" else "mean CPU ns/median thread bytes",
              round(sum(columns[3]) / len(columns[3])), median(columns[4]), "counters", counters)


def main():
    parser = arguments(__doc__)
    parser.add_argument("--warmup", type=int, default=6)
    parser.add_argument("--rounds", type=int, default=20)
    parser.add_argument("--pairs", type=int, default=5)
    args = parser.parse_args()
    if min(args.pairs, args.rounds, args.warmup) < 1:
        parser.error("Use positive process pairs, warmup and measured rounds")
    with TemporaryDirectory() as output:
        suffix, environment, java = clients(args, output)
        measure("cpp", [args.consumer / ("local_measure" + suffix)], args, environment)
        measure("java", [*java, "-Xbatch", "-XX:TieredStopAtLevel=1", "rgn.LocalJourneyMeasure",
                         args.jni.resolve(strict=True)], args, environment)


if __name__ == "__main__":
    main()
