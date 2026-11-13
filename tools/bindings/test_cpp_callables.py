"""Real Clang search contracts: method policy metadata and function components."""
import argparse
from dataclasses import asdict
import json
from common import ROOT, Frontend, owned
from cpp_callables import function, surface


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
    args = parser.parse_args()
    frontend = Frontend("clang++-22", wsl=args.wsl)
    query = surface(frontend, "rgn::SearchQuery", "rgn/planning/search.h")
    assert query.destructor.declared_virtual and query.destructor.access == "public"
    assert any(value.deleted for value in query.constructors)
    assert query.method("report").type.endswith("const noexcept")
    assert query.method("report").pure and query.method("report").declared_virtual
    assert query.method("advance").parameters[0].name == "maxExpansions"
    assert query.method("copyPath").parameters[0].name is None
    assert query.method("copyPath").type.endswith("noexcept")
    incremental = surface(frontend, "rgn::IncrementalSearchSession", "rgn/planning/incremental_search.h")
    assert incremental.destructor.declared_virtual
    assert incremental.method("advance").pure
    assert not incremental.method("reanchor").pure
    assert "CompoundStmt" not in json.dumps(asdict(incremental))
    assert "0x" not in json.dumps(asdict(query))
    print("PASS interfaces: explicit deletion, virtual destruction, qualifiers and optional capability")

    static = function(frontend, "rgn::SearchFactory", "rgn/planning/search_registry.h")
    repair = function(frontend, "rgn::IncrementalSearchFactory", "rgn/planning/incremental_search.h")
    assert static.result == "std::unique_ptr<SearchQuery>" and len(static.parameters) == 5
    assert static.parameters[0] == "SearchSpace &" and "WorkBudget &" in static.parameters
    assert repair.result == "std::unique_ptr<IncrementalSearchSession>" and len(repair.parameters) == 5
    assert repair.parameters[0] == "std::shared_ptr<const RevisableSearchGraph>"
    assert static.calling_convention == repair.calling_convention == "cdecl"
    print("PASS factories: native unique query, shared immutable graph, borrowed source/grant/resource")

    directory = owned(ROOT / "build/gradle/products/rgn-java-bindings/generated/cpp-callable-tests")
    if directory.exists():
        raise RuntimeError("Unfinished callable tests; inspect before retry")
    directory.mkdir(parents=True)
    header = directory / "search.h"
    search = (ROOT / "modules/rgn-kernel/include/rgn/planning/search.h").read_text(encoding="utf-8")
    registry = (ROOT / "modules/rgn-kernel/include/rgn/planning/search_registry.h").read_text(encoding="utf-8")
    include = frontend.root + "/" + header.relative_to(ROOT).as_posix()

    def changed_surface(source):
        header.write_text(source, encoding="utf-8")
        return surface(frontend, "rgn::SearchQuery", include)

    try:
        marker = "virtual SearchReport report() const noexcept = 0;"
        assert search.count(marker) == 1
        changed = changed_surface(search.replace(marker, "virtual SearchReport report() const = 0;", 1))
        assert changed.method("report").type == "SearchReport () const"
        extra = "virtual SearchReport report(std::uint64_t token) const noexcept = 0;"
        overloaded = changed_surface(search.replace(marker, marker + "\n    " + extra, 1))
        refused(lambda: overloaded.method("report"), "Missing or overloaded selected method")
        template = "template<class T> void extension(T value);"
        refused(lambda: changed_surface(search.replace(marker, marker + "\n    " + template, 1)),
                "Unclassified member declaration")
        print("PASS method drift: changed noexcept visible; overload and unclassified template refused")

        # The outer FunctionProtoType determines the signature; a nested callable
        # argument must not be mistaken for the factory's own prototype.
        marker = "    SearchSpace&, SearchState,"
        assert registry.count(marker) == 1
        header.write_text(registry.replace(marker, "    std::function<void()>, SearchSpace&, SearchState,", 1),
                          encoding="utf-8")
        nested = function(frontend, "rgn::SearchFactory", include)
        assert len(nested.parameters) == 6 and nested.parameters[0] == "std::function<void ()>"
        header.write_text(registry.replace(marker, "    SearchSpace*, SearchState,", 1), encoding="utf-8")
        changed = function(frontend, "rgn::SearchFactory", include)
        assert changed.parameters[0] == "SearchSpace *"
        declaration = ("using SearchFactory = std::function<std::unique_ptr<SearchQuery>(\n"
                       "    SearchSpace&, SearchState, WorkBudget&, SearchLimits, std::pmr::memory_resource&)>;")
        assert registry.count(declaration) == 1
        header.write_text(registry.replace(declaration, "using SearchFactory = SearchQuery*;", 1),
                          encoding="utf-8")
        refused(lambda: function(frontend, "rgn::SearchFactory", include), "Unclassified function alias")
        print("PASS factory drift: nested signature, reference/pointer change and unclassified alias")
    finally:
        owned(header)
        if header.is_file() and not header.is_symlink():
            header.unlink()
        directory.rmdir()


if __name__ == "__main__":
    main()
