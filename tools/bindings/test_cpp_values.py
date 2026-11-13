"""Check selected real search values and fail-closed shapes, without a JVM/JDK."""
import argparse
from common import ROOT, Frontend, owned
from cpp_values import ValueGraph

LEAVES = ("std::size_t", "std::uint64_t", "bool", "double", "int")
SEARCH = "rgn/planning/search.h"


def refused(operation, expected):
    try:
        operation()
    except RuntimeError as error:
        assert expected in str(error), str(error)
    else:
        raise AssertionError("Expected refusal: " + expected)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--wsl", action="store_true")
    parser.add_argument("--clang", default="clang++-22")
    args = parser.parse_args()
    frontend = Frontend(args.clang, wsl=args.wsl)
    assert frontend.java_home is None
    selected = {
        "rgn::SourceRevision": "rgn/support/source_revision.h",
        **{f"rgn::{name}": SEARCH for name in (
            "SearchState", "SearchAction", "SearchStatus", "SearchStatistics",
            "SearchReport", "SearchPathStep", "SearchLimits", "SearchEvaluation",
            "SearchSourceStatus", "SearchTransition")},
        **{f"rgn::{name}": "rgn/planning/incremental_search.h" for name in (
            "IncrementalSearchRequest", "IncrementalSearchLimits",
            "IncrementalSearchReport", "IncrementalSearchUpdate", "IncrementalUpdateStatus")}
    }
    graph = ValueGraph(frontend, selected, LEAVES).load()
    assert len(graph.nodes) == len(selected)
    assert graph.nodes["rgn::SearchReport"][1][0] == ("revision", "rgn::SourceRevision")
    assert graph.nodes["rgn::SearchPathStep"][1][1] == (
        "action", "std::optional<rgn::SearchAction>")
    assert graph.nodes["rgn::IncrementalSearchReport"][1][0] == ("search", "rgn::SearchReport")
    assert graph.nodes["rgn::SearchLimits"][1] == [
        ("maximumStates", "std::size_t"), ("maximumQueuedEntries", "std::size_t"),
        ("maximumBytes", "std::size_t")]
    kind, states = graph.nodes["rgn::SearchStatus"]
    assert kind == "enum" and states[0] == "inProgress" and states[-1] == "numericRange"
    print("PASS native values: 16 real static/incremental records/enums, no JDK or JNI input")

    # A backend must explicitly classify even a syntactically valid field type.
    unknown = ValueGraph(frontend, {"rgn::SearchReport": SEARCH}, LEAVES)
    refused(lambda: unknown.load(), "Unclassified binding value")
    ambiguous = ValueGraph(frontend, {"first::Value": SEARCH, "second::Value": SEARCH}, ())
    refused(lambda: ambiguous.qualify("Value"), "Unclassified binding value")
    refused(lambda: graph.qualify("std::vector<rgn::SearchState>"), "Unclassified binding value")
    print("PASS selection: missing types, ambiguous names and unclassified collections refused")

    directory = owned(ROOT / "build/gradle/products/rgn-java-bindings/generated/cpp-value-tests")
    if directory.exists():
        raise RuntimeError("Unfinished C++ value tests; inspect before retry")
    directory.mkdir(parents=True)
    header = directory / "search.h"
    baseline = (ROOT / "modules/rgn-kernel/include" / SEARCH).read_text(encoding="utf-8")
    source_header = frontend.root + "/" + header.relative_to(ROOT).as_posix()
    marker = "    std::uint64_t work{}, sourceCalls{}, expansions{}, generated{}, staleEntries{};"
    assert baseline.count(marker) == 1

    def statistics(source):
        header.write_text(source, encoding="utf-8")
        return ValueGraph(frontend, {"rgn::SearchStatistics": source_header}, LEAVES).load()

    try:
        expanded = statistics(baseline.replace(marker, marker + "\n    bool auditAvailable;", 1))
        assert ("auditAvailable", "bool") in expanded.nodes["rgn::SearchStatistics"][1]
        enum_marker = "enum class SearchStatus {"
        header.write_text(baseline.replace(enum_marker, enum_marker + "\n    newNativeStatus,", 1),
                          encoding="utf-8")
        updated = ValueGraph(frontend, {"rgn::SearchStatus": source_header}, LEAVES).load()
        assert updated.nodes["rgn::SearchStatus"][1][0] == "newNativeStatus"
        print("PASS source drift: real Clang sees new record field and enum member")

        for declaration, message in (
            ("void* unexpected;", "Unclassified binding value"),
            ("private:\n    bool hidden;", "Unclassified value field"),
            ("unsigned int flags:1;", "Unclassified value field"),
            ("unsigned int :1;", "Unclassified value field")):
            refused(lambda: statistics(baseline.replace(marker, marker + "\n    " + declaration, 1)),
                    message)
        too_wide = "\n".join(f"    bool extra{i};" for i in range(33))
        refused(lambda: statistics(baseline.replace(marker, marker + "\n" + too_wide, 1)),
                "Invalid value fields")
        print("PASS closed shapes: pointers, private/bit/unnamed fields and oversized records refused")
    finally:
        # Only this exact test-created header; never recursively delete an input tree.
        owned(header)
        if header.is_file() and not header.is_symlink():
            header.unlink()
        directory.rmdir()


if __name__ == "__main__":
    main()
