"""Generate the installable C projection of the static search factory and query."""
import argparse
from pathlib import Path

import c_values
from common import Frontend
from cpp_values import ValueGraph
from search_contract import QUERY_HEADER, REGISTRY_HEADER, query_operations
from cpp_callables import surface

TYPES = {
    "std::size_t": "size_t",
    "std::uint64_t": "uint64_t",
    "double": "double",
    "bool": "bool",
    "int": "int32_t",
    "rgn::SearchLimits": "RgnSearchLimits",
    "rgn::SearchSourceStatus": "RgnSearchSourceStatus",
    "rgn::SearchEvaluation": "RgnSearchEvaluation",
    "rgn::SearchTransition": "RgnSearchTransition",
    "rgn::SearchStatus": "RgnSearchStatus",
    "rgn::SearchStatistics": "RgnSearchStatistics",
    "rgn::SearchReport": "RgnSearchReport",
    "rgn::SourceRevision": "RgnSearchRevision",
    "rgn::SearchCopyStatus": "RgnSearchCopyStatus",
    "rgn::SearchState": "RgnSearchState",
    "rgn::SearchAction": "RgnSearchAction",
    "rgn::SearchPathStep": "RgnSearchStep",
    "std::optional<rgn::SearchAction>": "RgnSearchOptionalAction",
}

OPTIONAL_ACTION = "std::optional<rgn::SearchAction>"
SCALARS = ("std::size_t", "std::uint64_t", "double", "bool", "int")
INPUT_RECORDS = {"rgn::SearchLimits", "rgn::SourceRevision", "rgn::SearchState",
                 "rgn::SearchAction", "rgn::SearchEvaluation", "rgn::SearchTransition"}
SOURCE_METHODS = {
    "revision": "SourceRevision () const noexcept",
    "evaluate": "SearchEvaluation (SearchState, WorkContext &)",
    "expand": "SearchSourceStatus (SearchState, SearchTransitionSink &, WorkContext &)",
    "exhaustionStatus": "SearchSourceStatus () const noexcept",
}


def require_methods(frontend, header, name, expected):
    owner = surface(frontend, name, header)
    methods = [method for method in owner.methods if not method.deleted]
    if (len(methods) != len(expected) or {m.name: m.type for m in methods} != expected
            or not owner.destructor or not owner.destructor.declared_virtual
            or owner.fields or owner.static_fields or owner.bases
            or any(m.access != "public" or m.static or any(p.defaulted for p in m.parameters)
                   for m in methods)):
        raise RuntimeError("Unclassified callback source: " + name)


def declarations(frontend, query_header, registry_header):
    operations = query_operations(frontend, query_header, registry_header)
    require_methods(frontend, query_header, "rgn::SearchSpace", SOURCE_METHODS)
    require_methods(frontend, query_header, "rgn::SearchTransitionSink", {"offer": "bool (const SearchTransition &)"})
    types = {name: query_header for name in TYPES if name.startswith("rgn::")}
    values = ValueGraph(frontend, types, SCALARS).load()
    return values.nodes, operations


def capitalized(name):
    return name[0].upper() + name[1:]


def value_records(nodes):
    records, codecs = [], []
    for native, (kind, members) in nodes.items():
        target = TYPES[native]
        if kind == "record":
            if native == "rgn::SearchPathStep":
                records.append("typedef struct RgnSearchOptionalAction {\n"
                               "    bool present;\n    RgnSearchAction value;\n"
                               "} RgnSearchOptionalAction;\n")
                codecs.append("inline RgnSearchOptionalAction encode("
                              "const std::optional<rgn::SearchAction>& value) noexcept {\n"
                              "    return {value.has_value(), value ? encode(*value) : RgnSearchAction{}};\n}\n")
                codecs.append("inline std::optional<rgn::SearchAction> decode("
                              "RgnSearchOptionalAction value) noexcept {\n"
                              "    return value.present ? std::optional{decode(value.value)} : std::nullopt;\n}\n")
            fields = ((name, TYPES[member_type]) for name, member_type in members)
            records.append(c_values.record(target, fields))
            if native in INPUT_RECORDS:
                arguments = ", ".join(f"decode(value.{name})" if member_type.startswith("rgn::")
                                      else f"value.{name}" for name, member_type in members)
                codecs.append(f"inline {native} decode({target} value) noexcept {{ return {{{arguments}}}; }}\n")
            arguments = ", ".join(
                f"encode(value.{name})" if member_type.startswith("rgn::") or member_type == OPTIONAL_ACTION
                else f"value.{name}"
                for name, member_type in members
            )
            codecs.append(f"inline {target} encode(const {native}& value) noexcept {{ return {{{arguments}}}; }}\n")
        elif kind == "enum":
            prefix = {
                "rgn::SearchCopyStatus": "rgnSearchCopy",
                "rgn::SearchSourceStatus": "rgnSearchSource",
            }.get(native, "rgnSearch")
            invalid = "invalid" if native == "rgn::SearchSourceStatus" else None
            declaration, conversion = c_values.status(
                native, target, prefix, members, unsigned_constants=True, invalid=invalid)
            records.append(declaration)
            codecs.append(conversion)
        else:
            raise RuntimeError("Unclassified C value: " + native)
    return "".join(records), "".join(codecs)


def query_signatures(operations):
    callbacks, fields, functions = [], [], []
    for role, operation in operations.items():
        if role == "advance":
            (parameter,) = operation.parameters
            args = f", {TYPES[parameter.type]} {parameter.name}"
        elif role == "copyPath":
            args = ", RgnSearchStep* output, size_t capacity"
        else:
            args = ""
        result = {
            "advance": "RgnSearchReport",
            "report": "RgnSearchReport",
            "cancel": "void",
            "copyPath": "RgnSearchCopyStatus",
        }[role]
        suffix = capitalized(role)
        name = "ReportQuery" if role == "report" else suffix
        functions.append(f"{result} rgnSearch{name}(RgnSearchHandle* query{args});\n")
        # The span is scoped. The callback gets a capacity, never the caller's buffer.
        callback_args = ", size_t capacity" if role == "copyPath" else args
        callback = "RgnSearchOn" + suffix
        callbacks.append(f"typedef bool (*{callback})(void* state, RgnSearchScope scope{callback_args});\n")
        fields.append(f"    {callback} {role};\n")
    return "".join(callbacks), "".join(fields), "".join(functions)


ENTRIES = """/* Match the loaded contract before using records or handles. */
uint64_t rgnSearchAbiFingerprint(void);
size_t rgnSearchHandleBytes(void);

typedef struct RgnSearchHandle RgnSearchHandle;
typedef uint64_t RgnSearchScope;
typedef uint32_t RgnSearchChoice;
#define rgnSearchUseAStar 0u
#define rgnSearchUseDijkstra 1u
#define rgnSearchReject 2u

typedef RgnSearchChoice (*RgnSearchFactory)(void* state, RgnSearchScope scope,
                                             RgnSearchState initial, RgnSearchLimits limits);
typedef void (*RgnSearchRetire)(void* state);
typedef RgnSearchEvaluation (*RgnSearchEvaluate)(void* state, RgnSearchScope scope,
                                                 RgnSearchState vertex);
typedef RgnSearchSourceStatus (*RgnSearchExpand)(void* state, RgnSearchScope scope,
                                                 RgnSearchState vertex);
@CALLBACKS@
typedef struct RgnSearchHost {
    void* state;
    RgnSearchRetire retire;
    RgnSearchRevision revision;
    RgnSearchSourceStatus exhaustion;
    RgnSearchFactory create;
    RgnSearchEvaluate evaluate;
    RgnSearchExpand expand;
@FIELDS@} RgnSearchHost;
typedef struct RgnSearchOpened {
    RgnSearchStatus status;
    RgnSearchHandle* query;
} RgnSearchOpened;

/* A non-null state with a retire callback is consumed even on refusal. All
   callbacks are synchronous, non-unwinding and run on the owner thread. The
   source view and revision are fixed during the query; a ready expansion
   promises complete enumeration. Each null query operation callback delegates
   directly. The factory, evaluation and expansion callbacks are required. Costs and heuristics are finite and nonnegative;
   A* needs an admissible heuristic, and the goal heuristic must be zero.
   maximumHandleBytes caps the adapter owner. The delegate and staging share the
   search PMR byte limit. Statistics report fixed solver control bytes separately.
   Host storage, allocator overhead and the temporary built-in registry are excluded. */
RgnSearchOpened rgnSearchOpen(RgnSearchHost host, RgnSearchState initial,
                               RgnSearchLimits limits, size_t maximumHandleBytes, uint64_t work);
/* A live token is valid only on its callback thread and until it returns.
   False from available leaves remaining untouched. */
bool rgnSearchAvailable(RgnSearchScope scope, uint64_t* remaining);
/* Only source callbacks can consume extra credits. Stop on refusal. */
bool rgnSearchConsume(RgnSearchScope scope, uint64_t work);
/* Only expand may offer. False terminates emission for this callback. */
bool rgnSearchOffer(RgnSearchScope scope, RgnSearchTransition transition);
/* Run the pending query operation once; only the current query callback can run it. */
bool rgnSearchRun(RgnSearchScope scope);
/* Read a prepared step only from the current copy callback after a successful run. */
bool rgnSearchReadStep(RgnSearchScope scope, size_t index, RgnSearchStep* value);
/* Handle operations require a live owner on the opening thread, outside callbacks.
   Release accepts NULL. A refused copy leaves the caller's output untouched. */
void rgnSearchRelease(RgnSearchHandle* query);
"""


def render(frontend, query_header=QUERY_HEADER, registry_header=REGISTRY_HEADER):
    nodes, operations = declarations(frontend, query_header, registry_header)
    records, codecs = value_records(nodes)
    callbacks, fields, functions = query_signatures(operations)
    entries = ENTRIES.replace("@CALLBACKS@", callbacks).replace("@FIELDS@", fields)
    fingerprint = c_values.fingerprint(records + entries + functions)
    note = "// Generated from RGN C++ declarations. Preliminary C ABI.\n"
    return {
        "search.h": note + '#ifndef RGN_C_SEARCH_H\n#define RGN_C_SEARCH_H\n'
        '#include <stdbool.h>\n#include <stddef.h>\n#include <stdint.h>\n'
        f'#define rgnSearchAbiFingerprintValue 0x{fingerprint}ULL\n'
        '#ifdef __cplusplus\nextern "C" {\n#endif\n'
        + records + entries + functions + '#ifdef __cplusplus\n}\n#endif\n#endif\n',
        "search_codec.h": note + '#pragma once\n#include "search.h"\n'
        '#include <rgn/planning/search.h>\n#include <exception>\nnamespace rgn_c::search {\n'
        + codecs + '}\n',
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--clang", default="clang++-22")
    args = parser.parse_args()
    outputs = render(Frontend(args.clang))
    args.output.mkdir(parents=True, exist_ok=True)
    for name, contents in outputs.items():
        path = args.output / name
        data = contents.encode()
        if not path.exists() or path.read_bytes() != data:
            path.write_bytes(data)


if __name__ == "__main__":
    main()
