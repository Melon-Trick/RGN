"""Generate the private C projection used to exercise the static factory from Rust."""
import argparse
from pathlib import Path

from common import Frontend
from cpp_values import ValueGraph
import probe_exports
from search_contract import QUERY_HEADER, REGISTRY_HEADER, query_operations

TYPES = {
    "std::size_t": "size_t",
    "std::uint64_t": "uint64_t",
    "double": "double",
    "rgn::SearchLimits": "RgnSearchProbeLimits",
    "rgn::SearchStatus": "RgnSearchProbeStatus",
    "rgn::SearchStatistics": "RgnSearchProbeStatistics",
    "rgn::SearchReport": "RgnSearchProbeReport",
    "rgn::SourceRevision": "RgnSearchProbeRevision",
    "rgn::SearchCopyStatus": "RgnSearchProbeCopyStatus",
    "rgn::SearchState": "RgnSearchProbeState",
    "rgn::SearchAction": "RgnSearchProbeAction",
    "rgn::SearchPathStep": "RgnSearchProbeStep",
    "std::optional<rgn::SearchAction>": "RgnSearchProbeOptionalAction",
}

OPTIONAL_ACTION = "std::optional<rgn::SearchAction>"


def declarations(frontend, query_header, registry_header):
    operations = query_operations(frontend, query_header, registry_header)
    types = {name: query_header for name in TYPES if name.startswith("rgn::")}
    values = ValueGraph(frontend, types, ("std::size_t", "std::uint64_t", "double")).load()
    return values.nodes, operations


def capitalized(name):
    return name[0].upper() + name[1:]


def value_records(nodes):
    records, codecs = [], []
    for native, (kind, members) in nodes.items():
        target = TYPES[native]
        if kind == "record":
            if native == "rgn::SearchPathStep":
                records.append("typedef struct RgnSearchProbeOptionalAction {\n"
                               "    bool present;\n    RgnSearchProbeAction value;\n"
                               "} RgnSearchProbeOptionalAction;\n")
                codecs.append("inline RgnSearchProbeOptionalAction encode("
                              "const std::optional<rgn::SearchAction>& value) noexcept {\n"
                              "    return {value.has_value(), value ? encode(*value) : RgnSearchProbeAction{}};\n}\n")
            fields = "".join(f"    {TYPES[member_type]} {name};\n" for name, member_type in members)
            records.append(f"typedef struct {target} {{\n{fields}}} {target};\n")
            if native == "rgn::SearchLimits":
                arguments = ", ".join(f"value.{name}" for name, _ in members)
                codecs.append(f"inline {native} decode({target} value) noexcept {{ return {{{arguments}}}; }}\n")
            arguments = ", ".join(
                f"encode(value.{name})" if member_type.startswith("rgn::") or member_type == OPTIONAL_ACTION
                else f"value.{name}"
                for name, member_type in members
            )
            codecs.append(f"inline {target} encode(const {native}& value) noexcept {{ return {{{arguments}}}; }}\n")
        else:
            prefix = "rgnSearchProbeCopy" if native == "rgn::SearchCopyStatus" else "rgnSearchProbe"
            constants = [prefix + capitalized(name) for name in members]
            enumerators = ",\n".join(f"    {constant} = {i}" for i, constant in enumerate(constants))
            records.append(f"typedef uint32_t {target};\nenum {{\n{enumerators}\n}};\n")
            cases = "".join(f"    case {native}::{name}: return {constant};\n"
                            for name, constant in zip(members, constants, strict=True))
            codecs.append(f"inline {target} encode({native} value) noexcept {{\n"
                          f"    switch (value) {{\n{cases}    }}\n    std::terminate();\n}}\n")
    return "".join(records), "".join(codecs)


def query_signatures(operations):
    callbacks, fields, functions = [], [], []
    for role, operation in operations.items():
        if role == "advance":
            (parameter,) = operation.parameters
            args = f", {TYPES[parameter.type]} {parameter.name}"
        elif role == "copyPath":
            args = ", RgnSearchProbeStep* output, size_t capacity"
        else:
            args = ""
        result = {
            "advance": "RgnSearchProbeReport",
            "report": "RgnSearchProbeReport",
            "cancel": "void",
            "copyPath": "RgnSearchProbeCopyStatus",
        }[role]
        suffix = capitalized(role)
        name = "ReportQuery" if role == "report" else suffix
        functions.append(f"{result} rgnSearchProbe{name}(RgnSearchProbe* query{args});\n")
        # The span is scoped. The callback gets a capacity, never the caller's buffer.
        callback_args = ", size_t capacity" if role == "copyPath" else args
        callback = "RgnSearchProbeOn" + suffix
        callbacks.append(f"typedef bool (*{callback})(void* state, RgnSearchProbeScope scope{callback_args});\n")
        fields.append(f"    {callback} {role};\n")
    return "".join(callbacks), "".join(fields), "".join(functions)


ENTRIES = """typedef struct RgnSearchProbe RgnSearchProbe;
typedef uint64_t RgnSearchProbeScope;
typedef uint32_t RgnSearchProbeChoice;
enum {
    rgnSearchProbeUseAStar,
    rgnSearchProbeUseDijkstra,
    rgnSearchProbeReject
};
typedef RgnSearchProbeChoice (*RgnSearchProbeFactory)(void* state, RgnSearchProbeScope scope,
                                                     uint64_t initial, RgnSearchProbeLimits limits);
typedef void (*RgnSearchProbeRetire)(void* state);
@CALLBACKS@
typedef struct RgnSearchProbeHost {
    void* state;
    RgnSearchProbeFactory create;
    RgnSearchProbeRetire retire;
@FIELDS@} RgnSearchProbeHost;
typedef struct RgnSearchProbeOpened {
    RgnSearchProbeStatus status;
    RgnSearchProbe* query;
} RgnSearchProbeOpened;
/* With a non-null retire callback, consumes the host state even on refusal.
   The returned query is single-owner, thread-confined and non-reentrant. */
RgnSearchProbeOpened rgnSearchProbeOpen(RgnSearchProbeHost host, RgnSearchProbeLimits limits, uint64_t work);
/* The scope expires when create returns. False leaves remaining untouched. */
bool rgnSearchProbeAvailable(RgnSearchProbeScope scope, uint64_t* remaining);
/* The pending operation can run once, on the callback's thread and before it returns. */
bool rgnSearchProbeRun(RgnSearchProbeScope scope);
/* A completed delegate copy is visible here until the host callback returns. */
bool rgnSearchProbeReadStep(RgnSearchProbeScope scope, size_t index, RgnSearchProbeStep* value);
void rgnSearchProbeRelease(RgnSearchProbe* query);
"""


def render(frontend, query_header=QUERY_HEADER, registry_header=REGISTRY_HEADER, export_format=None):
    nodes, operations = declarations(frontend, query_header, registry_header)
    records, codecs = value_records(nodes)
    callbacks, fields, functions = query_signatures(operations)
    entries = ENTRIES.replace("@CALLBACKS@", callbacks).replace("@FIELDS@", fields)
    note = "// Generated from RGN C++ declarations. Private development probe.\n"
    outputs = {
        "search_probe.h": note + '#ifndef RGN_TEST_SEARCH_PROBE_H\n#define RGN_TEST_SEARCH_PROBE_H\n'
        '#include <stdbool.h>\n#include <stddef.h>\n#include <stdint.h>\n'
        '#ifdef __cplusplus\nextern "C" {\n#endif\n'
        + records + entries + functions + '#ifdef __cplusplus\n}\n#endif\n#endif\n',
        "search_probe_codec.h": note + '#pragma once\n#include "search_probe.h"\n'
        '#include <rgn/planning/search.h>\n#include <exception>\nnamespace search_probe {\n'
        + codecs + '}\n',
    }
    if export_format:
        outputs["probe." + export_format] = probe_exports.render(entries + functions, "rgnSearchProbe", export_format)
    return outputs


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--export-format", choices=probe_exports.FORMATS)
    args = parser.parse_args()
    outputs = render(Frontend("clang++-22"), export_format=args.export_format)
    args.output.mkdir(parents=True, exist_ok=True)
    for name, contents in outputs.items():
        path = args.output / name
        data = contents.encode()
        if not path.exists() or path.read_bytes() != data:
            path.write_bytes(data)


if __name__ == "__main__":
    main()
