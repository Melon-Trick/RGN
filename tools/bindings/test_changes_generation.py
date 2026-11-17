"""Focused producer/publisher checks, with real copied C++ declarations and bounded scratch."""
import argparse
import json
from pathlib import Path
import subprocess
import sys
import changes
import changes_c
from common import ROOT, Frontend, owned, publish, verify


def refused(operation, message):
    try:
        operation()
    except RuntimeError as error:
        if message not in str(error): raise
    else:
        raise AssertionError("Expected refusal: " + message)


def publisher(directory):
    output, stage = directory / "outputs", directory / "stage"
    output.mkdir(exist_ok=True); stage.mkdir(exist_ok=True)
    if any(stage.iterdir()): raise RuntimeError("Unfinished producer test stage")
    inputs, tools = {"source": "one"}, {"test": "bounded publisher"}
    sentinel = output / "sentinel.txt"
    sentinel.write_text("test-created unowned sentinel\n")
    (stage / "Before.java").write_text("class Before {}\n")
    publish(output, stage, inputs, tools)
    assert b"\r\n" not in (output / "manifest.json").read_bytes()
    before = (output / "Before.java").stat().st_mtime_ns
    (stage / "Before.java").write_text("class Before {}\n")
    publish(output, stage, inputs, tools)
    assert (output / "Before.java").stat().st_mtime_ns == before
    (stage / "After.java").write_text("class After {}\n")
    publish(output, stage, inputs, tools)
    assert not (output / "Before.java").exists() and sentinel.read_text() == "test-created unowned sentinel\n"
    verify(output, inputs)
    refused(lambda: verify(output, {"source": "changed"}), "stale")
    for i in range(33): (stage / (str(i) + ".java")).write_text("")
    refused(lambda: publish(output, stage, inputs, tools), "Invalid generated inventory")
    verify(output, inputs)
    print("Publisher: stable timestamps, retirement, unowned preservation, stale and bounded refusal passed")


def cross_language(frontend, directory, graph, baseline, bindgen):
    graph_path = directory / "search_graph.h"
    probe = directory / "changes.h"
    probe_path = frontend.root + "/" + probe.relative_to(ROOT).as_posix()
    before = "    std::uint64_t work{};"
    assert baseline.count(before) == 1
    added = baseline.replace(before, before + "\n    std::uint64_t auditTag{};", 1)
    for changed in (False, True, False):
        graph_path.write_text(added if changed else baseline, encoding="utf-8")
        java = changes.Projection(frontend)
        c = changes_c.render(frontend, graph)
        probe.write_text(c["changes.h"], encoding="utf-8")
        rust = frontend.run([bindgen, probe_path, "--no-rustfmt-bindings",
                             "--allowlist-type", "RgnChangeStatistics", "--", "-x", "c", "-std=c11"],
                            text=True).stdout
        for output in (java.records(), java.codec(), c["changes.h"], c["changes_codec.h"], rust):
            assert ("auditTag" in output) == changed
    print("Shared C++ field addition/removal flows to Java, C and bindgen without emitter edits")


def page_signature(frontend, directory, header, source, bindgen):
    native = frontend.root + "/" + header.relative_to(ROOT).as_posix()
    outputs = frontend.root + "/" + directory.relative_to(ROOT).as_posix()
    marker = "std::size_t begin"
    assert source.count(marker) == 1
    baseline = changes_c.render(frontend, native, "elf")
    header.write_text(source.replace(marker, "std::uint32_t begin"), encoding="utf-8")
    variant = changes_c.render(frontend, native, "elf")
    assert variant["changes.elf"] == baseline["changes.elf"]
    prior = baseline["changes.h"].splitlines()
    updated = variant["changes.h"].splitlines()
    assert prior[5].startswith("#define rgnChangeAbiFingerprintValue ")
    assert updated[5].startswith("#define rgnChangeAbiFingerprintValue ") and updated[5] != prior[5]
    prior[5] = updated[5]
    assert updated == [line.replace("typedef size_t RgnChangeIndex;",
                                    "typedef uint32_t RgnChangeIndex;") for line in prior]
    for name in ("changes.h", "changes_codec.h"):
        (directory / name).write_text(variant[name], encoding="utf-8")
    probe = outputs + "/changes.h"
    frontend.run([frontend.clang, "-x", "c", "-std=c11", "-pedantic-errors", "-fsyntax-only", probe])
    frontend.run([frontend.clang, "-std=c++20", "-fsyntax-only", "-I" + outputs,
                  "-I" + frontend.root + "/modules/rgn-kernel/include",
                  frontend.root + "/modules/rgn-c-bindings/src/changes.cpp"])
    rust = frontend.run([bindgen, probe, "--no-rustfmt-bindings",
                         "--allowlist-function", "rgnChangeRead", "--", "-x", "c", "-std=c11",
                         "-pedantic-errors"], text=True).stdout
    witness = directory / "page_index.rs"
    witness.write_text(
        "#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]\n"
        + rust
        + '\nconst _: unsafe extern "C" fn(*const RgnChangeHandle, u32, usize, u64, *mut u64, usize)'
        + " -> RgnChangeRead = rgnChangeRead;\n",
        encoding="utf-8")
    frontend.run(["rustc", "--edition=2021", "--crate-type", "lib", "--emit=metadata",
                  "-o", outputs + "/page_index.rmeta", outputs + "/" + witness.name])
    header.write_text(source.replace(marker, "std::int32_t begin"), encoding="utf-8")
    refused(lambda: changes_c.render(frontend, native, "elf"), "Unclassified page reader range scalar")
    header.write_text(source, encoding="utf-8")
    assert changes_c.render(frontend, native, "elf") == baseline
    print("Native page index width reached strict C11, the C++ bridge and generated Rust")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--wsl", action="store_true")
    parser.add_argument("--clang", default="clang++-22")
    parser.add_argument("--clang-java-home", required=True)
    parser.add_argument("--bindgen", help="Optional executable in the Clang environment for cross-language drift")
    args = parser.parse_args()
    directory = owned(ROOT / "build/gradle/products/rgn-java-bindings/generated/changes-tests")
    directory.mkdir(parents=True, exist_ok=True)
    header = directory / "jni_changes.h"
    search_header = directory / "search_change_page.h"
    search_source = changes.change_contract.INPUT_HEADER.read_text(encoding="utf-8")
    graph_source = changes.change_contract.INPUT_HEADER.with_name("search_graph.h").read_text(encoding="utf-8")
    search_source = search_source.replace("<rgn/planning/search_graph.h>", '"search_graph.h"')
    baseline = (ROOT / "modules/rgn-java-bindings/src/main/cpp" / changes.HEADER).read_text()
    baseline = baseline.replace("<rgn/planning/search_change_page.h>", '"search_change_page.h"')
    frontend = Frontend(args.clang, args.clang_java_home, args.wsl)
    original = changes.HEADER
    original_native = changes.NATIVE_HEADER
    try:
        changes.HEADER = frontend.root + "/" + header.relative_to(ROOT).as_posix()
        changes.NATIVE_HEADER = frontend.root + "/" + search_header.relative_to(ROOT).as_posix()
        search_header.write_text(search_source, encoding="utf-8")
        (directory / "search_graph.h").write_text(graph_source, encoding="utf-8")
        header.write_text(baseline.replace("    static ChangesBuild create", "    void* unsupportedExport();\n    static ChangesBuild create", 1))
        refused(lambda: changes.Projection(frontend), "Unclassified change owner shape")
        marker = "    ChangesInfo inspect() const noexcept;"
        assert baseline.count(marker) == 1
        for member, expected in (
            ("ChangesInfo inspect(std::uint64_t value) const noexcept;", "Unclassified change owner shape"),
            ("static std::uint64_t unexpectedState;", "Unclassified change owner shape"),
            ("template<class T> T unsupported(T value);", "Unclassified member declaration")):
            header.write_text(baseline.replace(marker, marker + "\n    " + member, 1))
            refused(lambda: changes.Projection(frontend), expected)
        marker = "    rgn::SearchChangeStatistics statistics;"
        controls = "    static ChangesControls controls() noexcept;"
        assert baseline.count(controls) == 1
        header.write_text(baseline.replace(controls, "    static void* controls() noexcept;", 1))
        refused(lambda: changes.Projection(frontend), "Unclassified change controls policy")
        assert baseline.count(marker) == 1
        header.write_text(baseline.replace(marker, marker + "\n    std::uint64_t auditTag;", 1))
        expanded = changes.Projection(frontend)
        assert "auditTag" in expanded.records() and "value.auditTag" in expanded.codec()
        header.write_text(baseline.replace(marker, marker + "\n    void* unsupportedBorrow;", 1))
        refused(lambda: changes.Projection(frontend), "Unclassified binding value")
        header.write_text(baseline)
        search_header.write_text(search_source.replace("enum class SearchChangePageStatus {",
                                          "enum class SearchChangePageStatus {\n    unknownStatus,", 1), encoding="utf-8")
        refused(lambda: changes.Projection(frontend), "Unclassified status mapping")
        # Reading common structural values must not weaken the family's policies.
        search_header.write_text(search_source.replace("    SearchChangePageStatus status;",
                                          "    SearchChangePageStatus status;\n    std::uint64_t extra;", 1), encoding="utf-8")
        refused(lambda: changes.Projection(frontend), "Page lifetime/cap policy changed")
        if args.bindgen:
            search_header.write_text(search_source, encoding="utf-8")
            cross_language(frontend, directory, changes.NATIVE_HEADER, graph_source, args.bindgen)
            page_signature(frontend, directory, search_header, search_source, args.bindgen)
        print("Real Clang declarations: added field follows source; unknown owner/borrow/status/page refused")
        publisher(directory)
        # The verifier must be independent of the caller's cwd and ../ spelling,
        # matching the command used by direct CMake configuration.
        subprocess.run([sys.executable, "-B", str(ROOT / "modules/rgn-java-bindings/../../tools/bindings/changes.py"), "--verify"],
                       cwd=directory, check=True)
        manifest = json.loads((changes.OUTPUT / "manifest.json").read_text())
        for name in manifest["inputs"]:
            assert ".." not in Path(name).parts
        for name in manifest["outputs"]:
            assert b"\r\n" not in (changes.OUTPUT / name).read_bytes()
        print("Product verification: caller-independent paths and Git LF fingerprints passed")
    finally:
        changes.HEADER = original
        changes.NATIVE_HEADER = original_native
        # This exact fixed directory contains only files created above. Resolve
        # against its owned root, then unlink files and prune empty directories.
        for path in sorted(directory.rglob("*"), key=lambda p: len(p.parts), reverse=True):
            owned(path)
            if path.is_file() and not path.is_symlink(): path.unlink()
            elif path.is_dir(): path.rmdir()
        directory.rmdir()


if __name__ == "__main__":
    main()
