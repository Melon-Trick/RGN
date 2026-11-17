"""Check selected session operations against a changed native header and Rust."""
import argparse
from pathlib import Path
from tempfile import TemporaryDirectory

from common import Frontend, ROOT
from probe_exports import declared_symbols
from session_c import HEADER, REPORT_GROUPS, session_reports
from test_changes_generation import refused


def compile_projection(frontend, scratch, headers, package_header, baseline, entries, source):
    assert package_header.count(baseline) == 1, "Rebuild rgn_c_bindings before testing generation"
    header = scratch / "session.h"
    header.write_text(package_header.replace(baseline, entries), encoding="utf-8")
    bridge = scratch / "session_reports.cpp"
    bridge.write_text(source, encoding="utf-8")
    frontend.run([frontend.clang, "-x", "c", "-std=c11", "-pedantic-errors", "-fsyntax-only",
                  "-I" + str(headers), header])
    # Keep the generated codec here so its quoted session.h include also
    # resolves to the mutated projection rather than the installed original.
    (scratch / "session_codec.h").write_bytes((headers / "session_codec.h").read_bytes())
    frontend.run([frontend.clang, "-std=c++20", "-c", *frontend.includes, "-I" + str(headers),
                  "-I" + str(ROOT / "modules/rgn-c-bindings/src"), bridge, "-o", scratch / "reports.o"])
    return header


def rust_declarations(frontend, bindgen, header, headers):
    return frontend.run([bindgen, header, "--no-rustfmt-bindings",
                         "--allowlist-function", "rgnSession(Report|Advance|Pending|Interrupt)", "--", "-x", "c",
                         "-std=c11", "-pedantic-errors", "-I" + str(headers)], text=True).stdout


def check(frontend, scratch, headers, bindgen, rustc):
    native = scratch / HEADER
    native.parent.mkdir(parents=True)
    original = (ROOT / "modules/rgn-kernel/include" / HEADER).read_text(encoding="utf-8")
    native.write_text(original, encoding="utf-8")
    baseline, _ = session_reports(frontend)
    package_header = (headers / "session.h").read_text(encoding="utf-8")
    exported = declared_symbols(baseline, "rgn")
    signature = "    virtual NavigationSessionReport advance(std::uint64_t maximumSteps) = 0;"
    assert original.count(signature) == 1

    native.write_text(original.replace(signature, signature.replace("uint64_t", "uint32_t")), encoding="utf-8")
    entries, source = session_reports(frontend)
    assert entries == baseline.replace("uint64_t maximumSteps", "uint32_t maximumSteps")
    assert declared_symbols(entries, "rgn") == exported
    header = compile_projection(frontend, scratch, headers, package_header, baseline, entries, source)
    rust = rust_declarations(frontend, bindgen, header, headers)
    witness = scratch / "advance.rs"
    witness.write_text(
        "#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]\n" + rust +
        '\nconst _: unsafe extern "C" fn(*mut RgnSessionHandle, u32, *mut RgnSessionReport)'
        ' -> RgnExecutionStatus = rgnSessionAdvance;\n', encoding="utf-8")
    frontend.run([rustc, "--edition=2021", "--crate-type", "lib", "--emit=metadata",
                  "-o", scratch / "advance.rmeta", witness])
    print("Changed native step width reached C11, the compiled bridge and Rust")

    native.write_text(original.replace(signature, signature.replace("uint64_t", "int64_t")), encoding="utf-8")
    refused(lambda: session_reports(frontend), "Unclassified session report: advance")
    native.write_text(original.replace(signature + "\n", ""), encoding="utf-8")
    refused(lambda: session_reports(frontend), "Missing or overloaded selected method: rgn::NavigationSession::advance")
    groups = tuple((placeholder, tuple(name for name in names if name != "advance"))
                   for placeholder, names in REPORT_GROUPS)
    entries, source = session_reports(frontend, groups=groups)
    assert declared_symbols(entries, "rgn") == [name for name in exported if name != "rgnSessionAdvance"]
    header = compile_projection(frontend, scratch, headers, package_header, baseline, entries, source)
    rust = rust_declarations(frontend, bindgen, header, headers)
    assert "rgnSessionAdvance" not in rust and "rgnSessionReport" in rust
    print("Unsupported signature refused; deselection retired the declaration, bridge and export")

    signature_changes = {
        "pending": ("const MovementCommand* pending()", "MovementCommand* pending()"),
        "requestInterruption": ("requestInterruption() noexcept", "requestInterruption()"),
    }
    for method, (before, after) in signature_changes.items():
        assert original.count(before) == 1
        native.write_text(original.replace(before, after), encoding="utf-8")
        refused(lambda: session_reports(frontend), "Unclassified session report: " + method)

    native.write_text(original, encoding="utf-8")
    groups = tuple((placeholder, tuple(name for name in names if name not in signature_changes))
                   for placeholder, names in REPORT_GROUPS)
    entries, source = session_reports(frontend, groups=groups)
    removed = {"rgnSessionPending", "rgnSessionInterrupt"}
    assert declared_symbols(entries, "rgn") == [name for name in exported if name not in removed]
    header = compile_projection(frontend, scratch, headers, package_header, baseline, entries, source)
    rust = rust_declarations(frontend, bindgen, header, headers)
    assert all(symbol not in source and symbol not in rust for symbol in removed)
    assert "rgnSessionReport" in rust
    print("Borrow and interruption drift refused; both deselected exports disappeared from C and Rust")

    ports = "std::span<const SearchState> sourcePorts() const noexcept"
    assert original.count(ports) == 1
    native.write_text(original.replace(ports, ports.replace("const SearchState", "SearchState")),
                      encoding="utf-8")
    refused(lambda: session_reports(frontend), "Unclassified session borrow: sourcePorts")
    print("Mutable source ports refused before the C projection")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--generated", type=Path, required=True, help="C package's generated build directory")
    parser.add_argument("--clang", default="clang++-22")
    parser.add_argument("--bindgen", default="bindgen")
    parser.add_argument("--rustc", default="rustc")
    args = parser.parse_args()
    with TemporaryDirectory(prefix="session-projection-", dir=ROOT / "build") as directory:
        scratch = Path(directory)
        include = ROOT / "modules/rgn-kernel/include"
        frontend = Frontend(args.clang, kernel_includes=(str(scratch), str(include)))
        check(frontend, scratch, args.generated.resolve(), args.bindgen, args.rustc)


if __name__ == "__main__":
    main()
