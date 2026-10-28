"""Exercise only the native pinned-observation input boundary; never build a world."""

import argparse
from collections import Counter
from pathlib import Path
import subprocess
import tempfile


def check(binary, fixture, scratch=None):
    lines = fixture.read_text(encoding="utf-8").splitlines()
    header = [line for line in lines if line.startswith("#")]
    rows = [line.split(",") for line in lines if not line.startswith("#")]
    counts = Counter()
    with tempfile.TemporaryDirectory(prefix="rgn-pinned-input-", dir=scratch) as raw:
        root = Path(raw)

        def run(name, category, data, message=None):
            path = root / (name + ".csv")
            if data is not None:
                path.write_bytes(data)
            result = subprocess.run(
                [str(binary), "--check-reserved-cases", str(path)],
                capture_output=True, text=True, encoding="utf-8", timeout=10,
            )
            if message is None:
                if result.returncode != 0 or result.stdout.strip() != "reserved_case_rows=32":
                    raise AssertionError((name, result.returncode, result.stdout, result.stderr))
            elif result.returncode != 1 or message not in result.stderr:
                raise AssertionError((name, result.returncode, result.stdout, result.stderr))
            counts[category] += 1

        def encode(values, ending="\n"):
            return (ending.join(header + [",".join(row) for row in values]) + ending).encode()

        for name, ending in [("lf", "\n"), ("crlf", "\r\n")]:
            run(name, "valid", encode(rows, ending))
        run("no-final-newline", "valid", encode(rows).rstrip(b"\n"))
        for name, column, value in [("nan", 4, "nan"), ("overflow", 4, "1e100"),
                                    ("trailing-junk", 5, "1tail"), ("negative-id", 0, "-1"),
                                    ("ordinal", 0, "8"), ("phase", 1, "2"),
                                    ("provider", 2, "2"), ("raw-flag", 3, "2")]:
            changed = [row.copy() for row in rows]
            changed[-1][column] = value
            run(name, "fields", encode(changed), "invalid pinned reservation observation")
        run("missing-row", "cardinality", encode(rows[:-1]), "incomplete pinned reservation observations")
        run("empty", "cardinality", b"", "incomplete pinned reservation observations")
        run("duplicate", "identity", encode(rows + [rows[0]]), "duplicate observation")
        run("duplicate-crlf", "identity", encode(rows + [rows[0]], "\r\n"), "duplicate observation")
        changed = [row.copy() for row in rows]
        changed[-1][-1] = str(float(changed[-1][-1]) + 1)
        run("world-edit", "identity", encode(changed), "inconsistent pinned world edit")
        run("missing-file", "availability", None, "cannot open pinned reservation observations")
    print("reserved_input_contracts=" + str(sum(counts.values())))
    print("categories=" + ",".join(f"{name}:{count}" for name, count in sorted(counts.items())))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("fixture", type=Path)
    parser.add_argument("--scratch", type=Path, help="Existing caller-owned writable directory for temporary input files")
    args = parser.parse_args()
    check(args.binary.resolve(), args.fixture.resolve(), args.scratch)


if __name__ == "__main__":
    main()
