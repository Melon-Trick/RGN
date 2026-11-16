# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
"""Add one diagnostic in a native header copy and compile the derived views."""
import json
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import execution_c
import execution_codegen


def run(command, **kwargs):
    subprocess.run(command, check=True, timeout=60, **kwargs)


def main():
    clang, bindgen, rustc, export_format, generated = sys.argv[1:]
    generated = Path(generated).resolve()
    source = Path(__file__).resolve()
    root = source.parents[3]
    kernel = root / "modules/rgn-kernel/include"
    relative = Path("rgn/navigation/execution.h")
    original = kernel / relative
    native = original.read_bytes()
    header = "execution_bridge.h"
    bridge = "execution_bridge.cpp"
    manifest = "probe." + export_format
    baseline = {name: (generated / name).read_bytes() for name in (header, bridge, manifest)}
    field = "diagnosticsTag"
    marker = b"    std::size_t peakPreparationBytes;"
    assert native.count(marker) == 1
    assert sum(map(len, baseline.values())) <= 256 << 10
    assert (generated / "bindings.rs").stat().st_size <= 256 << 10

    with TemporaryDirectory(prefix="execution-field-", dir=generated) as directory:
        staged = Path(directory)
        overlay = staged / "include"
        variant = overlay / relative
        variant.parent.mkdir(parents=True)
        variant.write_bytes(native.replace(marker, marker + b"\n    std::uint64_t diagnosticsTag{};", 1))
        operations, values = execution_codegen.contract(overlay)
        execution_c.emit(staged, export_format, operations, values)
        java = staged / "java"
        java.mkdir()
        execution_codegen.emit_java(java, values)
        assert f"uint64_t {field};" in (staged / header).read_text()
        assert f"value.{field}" in (staged / bridge).read_text()
        assert f"BigInteger {field}" in (java / "ExecutionReport.java").read_text()
        assert f"value.{field}" in (java / "native_values.h").read_text()
        assert (staged / manifest).read_bytes() == baseline[manifest]

        run([clang, "-x", "c", "-std=c11", "-pedantic-errors", "-fsyntax-only", staged / header])
        run([clang, "-std=c++20", "-fsyntax-only", "-I" + str(overlay), "-I" + str(kernel),
             "-I" + str(source.parents[1] / "cpp"), staged / bridge])

        bindings = staged / "bindings.rs"
        run([bindgen, staged / header, "--allowlist-type", "RgnExecutionProbe.*",
             "--allowlist-function", "rgnExecutionProbe.*", "--allowlist-var", "rgnExecutionProbe.*",
             "--no-rustfmt-bindings", "--output", bindings, "--", "-x", "c", "-std=c11"])
        witness = staged / "field.rs"
        probe = json.dumps(str(source.with_name("probe.rs")), ensure_ascii=False)
        witness.write_text(f'include!({probe});\n'
                           f'const _: fn(RgnExecutionProbeExecutionReport) -> u64 = |v| v.{field};\n',
                           encoding="utf-8")
        run([rustc, "--test", "--edition=2021", "--emit=metadata", witness,
             "-o", staged / "probe.rmeta"], env=dict(os.environ, RGN_EXECUTION_BINDINGS=str(bindings)))

    assert original.read_bytes() == native
    assert {name: (generated / name).read_bytes() for name in baseline} == baseline
    print("One native field reaches Java, JNI, strict C and Rust. Zero manual signature or codec edits.")


if __name__ == "__main__":
    main()
