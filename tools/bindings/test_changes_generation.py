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
    probe = directory / "changes_probe.h"
    probe_path = frontend.root + "/" + probe.relative_to(ROOT).as_posix()
    before = "    std::uint64_t work{};"
    assert baseline.count(before) == 1
    added = baseline.replace(before, before + "\n    std::uint64_t auditTag{};", 1)
    for changed in (False, True, False):
        graph_path.write_text(added if changed else baseline, encoding="utf-8")
        java = changes.Projection(frontend)
        c = changes_c.render(frontend, graph)
        probe.write_text(c["changes_probe.h"], encoding="utf-8")
        rust = frontend.run([bindgen, probe_path, "--no-rustfmt-bindings",
                             "--allowlist-type", "RgnChangeStatistics", "--", "-x", "c", "-std=c11"],
                            text=True).stdout
        for output in (java.records(), java.codec(), c["changes_probe.h"], c["changes_codec.h"], rust):
            assert ("auditTag" in output) == changed
    print("Shared C++ field addition/removal flows to Java, C and bindgen without emitter edits")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--wsl", action="store_true")
    parser.add_argument("--clang-java-home", required=True)
    parser.add_argument("--bindgen", help="Optional executable in the Clang environment for cross-language drift")
    args = parser.parse_args()
    directory = owned(ROOT / "build/gradle/products/rgn-java-bindings/generated/changes-tests")
    directory.mkdir(parents=True, exist_ok=True)
    header = directory / "changes.h"
    search_header = directory / "search_change_page.h"
    search_source = changes.change_contract.INPUT_HEADER.read_text(encoding="utf-8")
    graph_source = changes.change_contract.INPUT_HEADER.with_name("search_graph.h").read_text(encoding="utf-8")
    search_source = search_source.replace("<rgn/planning/search_graph.h>", '"search_graph.h"')
    baseline = (ROOT / "modules/rgn-java-bindings/src/main/cpp" / changes.HEADER).read_text()
    baseline = baseline.replace("<rgn/planning/search_change_page.h>", '"search_change_page.h"')
    frontend = Frontend("clang++-22", args.clang_java_home, args.wsl)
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
