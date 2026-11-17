"""Exercise an allowed native index-width change through both probe adapters."""
import json
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory


def run(command, *, env=None):
    subprocess.run(command, env=env, check=True, timeout=60)


def main():
    contract, generator, clang, bindgen, rustc, rust_source, export_format, generated = sys.argv[1:]
    contract, generated = Path(contract), Path(generated)
    root = Path(generator).resolve().parents[2]
    before = (generated / "replay_probe.h").read_text(encoding="utf-8")
    native = contract.read_text(encoding="utf-8")
    target = "approve(std::size_t member,"
    output = "std::span<std::uint64_t> progress"
    assert native.count(target) == native.count(output) == 1
    assert "uint64_t* progress, size_t progressCapacity);" in before
    with TemporaryDirectory(prefix="width-", dir=generated) as directory:
        directory = Path(directory)
        variant = directory / contract.name
        variant.write_text(native.replace(target, "approve(std::uint32_t member,"), encoding="utf-8")
        run([sys.executable, "-B", generator, "--header", str(variant), "--output", str(directory),
             "--clang", clang, "--export-format", export_format])
        header = directory / "replay_probe.h"
        after = header.read_text(encoding="utf-8")
        old = "typedef size_t RgnReplayProbeMember;"
        new = "typedef uint32_t RgnReplayProbeMember;"
        assert before.count(old) == after.count(new) == 1 and before.replace(old, new) == after
        manifest = "probe." + export_format
        assert (directory / manifest).read_bytes() == (generated / manifest).read_bytes()
        run([clang, "-x", "c", "-std=c11", "-pedantic-errors", "-fsyntax-only", str(header)])
        run([clang, "-std=c++20", "-fsyntax-only", "-I" + str(directory),
             "-I" + str(root / "modules/rgn-kernel/include"),
             "-I" + str(root / "modules/rgn-studio/src"),
             str(root / "platform-test/bindings-generation/cpp/replay_probe.cpp")])
        bindings = directory / "bindings.rs"
        run([bindgen, str(header), "--allowlist-type", "RgnReplayProbe.*",
             "--allowlist-function", "rgnReplayProbe.*", "--allowlist-var", "rgnReplayProbe.*",
             "--no-rustfmt-bindings", "--output", str(bindings), "--", "-x", "c", "-std=c11",
             "-pedantic-errors"])
        witness = directory / "width.rs"
        source = json.dumps(str(Path(rust_source).resolve()), ensure_ascii=False)
        witness.write_text(f'include!({source});\nconst _: raw::RgnReplayProbeMember = u32::MAX;\n',
                           encoding="utf-8")
        run([rustc, "--test", "--edition=2021", "--emit=metadata", str(witness),
             "-o", str(directory / "probe.rmeta")],
            env=dict(os.environ, RGN_REPLAY_BINDINGS=str(bindings)))
        refused = directory / "unsupported"
        for text, operation in (
                (native.replace(target, "approve(std::int32_t member,"), "approve"),
                (native.replace(output, "std::span<const std::uint64_t> progress"), "open")):
            variant.write_text(text, encoding="utf-8")
            check = subprocess.run(
                [sys.executable, "-B", generator, "--header", str(variant), "--output", str(refused),
                 "--clang", clang, "--export-format", export_format],
                capture_output=True, text=True, timeout=60)
            assert check.returncode and f"Unclassified replay parameter: {operation}" in check.stderr
            assert not refused.exists()
    assert contract.read_text(encoding="utf-8") == native
    assert (generated / "replay_probe.h").read_text(encoding="utf-8") == before
    print("C++ index width and mutable progress contract checked in strict C and Rust")


if __name__ == "__main__":
    main()
