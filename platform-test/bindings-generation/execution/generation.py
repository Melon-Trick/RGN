# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
"""Qualify field drift from the native execution report through C, Rust and Java."""
import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import sys
from tempfile import TemporaryDirectory

PROBE = Path(__file__).resolve().parents[1]
ROOT = PROBE.parents[1]
sys.path.insert(0, str(ROOT / "tools/bindings"))
sys.path.insert(0, str(PROBE))

from common import Frontend
from cpp_values import ValueGraph
import execution_c
import probe_exports
from values import Values


def run(command, **kwargs):
    result = subprocess.run(command, capture_output=True, timeout=60, **kwargs)
    if result.returncode:
        raise RuntimeError(result.stderr.decode(errors="replace")[-5000:])


def fingerprint(data):
    match = re.search(r"^#define rgnExecutionAbiFingerprintValue 0x[0-9a-f]+ULL$", data, re.M)
    if not match:
        raise RuntimeError("Missing execution fingerprint")
    return match.group()


def check_field(args, baseline, staged):
    frontend = Frontend(args.clang)
    kernel = ROOT / "modules/rgn-kernel/include"
    original = kernel / execution_c.HEADER
    overlay = staged / "include"
    variant = overlay / execution_c.HEADER
    variant.parent.mkdir(parents=True)
    source = original.read_bytes()
    field = "diagnosticsTag"
    marker = b"    std::size_t peakPreparationBytes;"
    assert source.count(marker) == 1
    variant.write_bytes(source.replace(marker, marker + b"\n    std::uint64_t diagnosticsTag{};", 1))
    outputs = execution_c.render(frontend, variant.as_posix())
    header, codec = outputs.values()
    assert f"uint64_t {field};" in header and f"value.{field}" in codec
    assert fingerprint(baseline) != fingerprint(header)
    assert probe_exports.render(header, "rgnExecution", "elf") == probe_exports.render(
        baseline, "rgnExecution", "elf")
    for name, data in outputs.items():
        (staged / name).write_text(data, encoding="utf-8")
    run([args.clang, "-x", "c", "-std=c11", "-pedantic-errors", "-fsyntax-only", staged / "execution.h"])
    run([args.clang, "-std=c++20", "-fsyntax-only", "-I" + str(overlay), "-I" + str(kernel),
         "-I" + str(staged), ROOT / "modules/rgn-c-bindings/src/execution.cpp"])

    declarations = {name: variant.as_posix() if path == execution_c.HEADER else path
                    for name, path in execution_c.DECLARATIONS.items()}
    graph = ValueGraph(frontend, declarations, execution_c.SCALARS)
    graph.add("rgn::ExecutionReport")
    java = Values(header="execution_probe.h")
    java.nodes = graph.nodes
    directory = staged / "java"
    directory.mkdir()
    java.emit(directory)
    assert f"BigInteger {field}" in (directory / "ExecutionReport.java").read_text()
    assert f"value.{field}" in (directory / "native_values.h").read_text()

    bindings = staged / "bindings.rs"
    run([args.bindgen, staged / "execution.h", "--allowlist-type", "RgnExecution.*",
         "--allowlist-function", "rgnExecution.*", "--allowlist-var", "rgnExecution.*",
         "--no-rustfmt-bindings", "--output", bindings, "--", "-x", "c", "-std=c11"])
    witness = staged / "field.rs"
    probe = json.dumps(str(Path(__file__).resolve().with_name("probe.rs")), ensure_ascii=False)
    witness.write_text(f'include!({probe});\n'
                       f'const _: fn(RgnExecutionReport) -> u64 = |v| v.{field};\n',
                       encoding="utf-8")
    run([args.rustc, "--test", "--edition=2021", "--emit=metadata", witness,
         "-o", staged / "probe.rmeta"], env=dict(os.environ, RGN_EXECUTION_BINDINGS=str(bindings)))
    assert original.read_bytes() == source


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--clang", required=True)
    parser.add_argument("--bindgen", required=True)
    parser.add_argument("--rustc", required=True)
    parser.add_argument("--installed-header", type=Path, required=True)
    parser.add_argument("--scratch", type=Path, required=True)
    args = parser.parse_args()
    scratch = args.scratch.resolve()
    if not scratch.is_dir():
        raise RuntimeError("Execution generation needs an existing scratch directory")
    baseline = args.installed_header.read_text(encoding="utf-8")
    with TemporaryDirectory(prefix="execution-field-", dir=scratch) as directory:
        check_field(args, baseline, Path(directory))
    assert args.installed_header.read_text(encoding="utf-8") == baseline
    print("One native report field reaches the C codec, Rust and the Java/JNI value projections.")


if __name__ == "__main__":
    main()
