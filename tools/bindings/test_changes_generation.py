"""Focused producer/publisher checks, with real copied C++ declarations and bounded scratch."""
import argparse
import json
from pathlib import Path
import subprocess
import sys
import changes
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


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--wsl", action="store_true")
    parser.add_argument("--clang-java-home", required=True)
    args = parser.parse_args()
    directory = owned(ROOT / "build/gradle/products/rgn-java-bindings/generated/changes-tests")
    directory.mkdir(parents=True, exist_ok=True)
    header = directory / "changes.h"
    baseline = (ROOT / "modules/rgn-java-bindings/src/main/cpp" / changes.HEADER).read_text()
    frontend = Frontend("clang++-22", args.clang_java_home, args.wsl)
    original = changes.HEADER
    try:
        changes.HEADER = frontend.root + "/" + header.relative_to(ROOT).as_posix()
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
        header.write_text(baseline.replace("enum class ChangesPageStatus {",
                                          "enum class ChangesPageStatus {\n    unknownStatus,", 1))
        refused(lambda: changes.Projection(frontend), "Unclassified status mapping")
        # Reading common structural values must not weaken the family's policies.
        header.write_text(baseline.replace("    ChangesPageStatus status;",
                                          "    ChangesPageStatus status;\n    std::uint64_t extra;", 1))
        refused(lambda: changes.Projection(frontend), "Page lifetime/cap policy changed")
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
        # This exact fixed directory contains only files created above. Resolve
        # against its owned root, then unlink files and prune empty directories.
        for path in sorted(directory.rglob("*"), key=lambda p: len(p.parts), reverse=True):
            owned(path)
            if path.is_file() and not path.is_symlink(): path.unlink()
            elif path.is_dir(): path.rmdir()
        directory.rmdir()


if __name__ == "__main__":
    main()
