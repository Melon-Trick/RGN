"""Generate the private C projection used to exercise the static factory from Rust."""
import argparse
from pathlib import Path

from common import Frontend
from cpp_values import ValueGraph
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
}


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
            fields = "".join(f"    {TYPES[member_type]} {name};\n" for name, member_type in members)
            records.append(f"typedef struct {target} {{\n{fields}}} {target};\n")
            if native == "rgn::SearchLimits":
                arguments = ", ".join(f"value.{name}" for name, _ in members)
                codecs.append(f"inline {native} decode({target} value) noexcept {{ return {{{arguments}}}; }}\n")
            arguments = ", ".join(
                f"encode(value.{name})" if member_type.startswith("rgn::") else f"value.{name}"
                for name, member_type in members
            )
            codecs.append(f"inline {target} encode(const {native}& value) noexcept {{ return {{{arguments}}}; }}\n")
        else:
            constants = [f"rgnSearchProbe{capitalized(name)}" for name in members]
            enumerators = ",\n".join(f"    {constant} = {i}" for i, constant in enumerate(constants))
            records.append(f"typedef uint32_t {target};\nenum {{\n{enumerators}\n}};\n")
            cases = "".join(f"    case {native}::{name}: return {constant};\n"
                            for name, constant in zip(members, constants, strict=True))
            codecs.append(f"inline {target} encode({native} value) noexcept {{\n"
                          f"    switch (value) {{\n{cases}    }}\n    std::terminate();\n}}\n")
    return "".join(records), "".join(codecs)


def advance_signature(operation):
    (parameter,) = operation.parameters
    # The selected native query policy guarantees a report and a scalar slice.
    return f"RgnSearchProbeReport rgnSearchProbeAdvance(RgnSearchProbe* query, {TYPES[parameter.type]} {parameter.name})"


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
typedef struct RgnSearchProbeHost {
    void* state;
    RgnSearchProbeFactory create;
    RgnSearchProbeRetire retire;
} RgnSearchProbeHost;
typedef struct RgnSearchProbeOpened {
    RgnSearchProbeStatus status;
    RgnSearchProbe* query;
} RgnSearchProbeOpened;
/* With a non-null retire callback, consumes the host state even on refusal.
   The returned query is single-owner, thread-confined and non-reentrant. */
RgnSearchProbeOpened rgnSearchProbeOpen(RgnSearchProbeHost host, RgnSearchProbeLimits limits, uint64_t work);
/* The scope expires when create returns. False leaves remaining untouched. */
bool rgnSearchProbeAvailable(RgnSearchProbeScope scope, uint64_t* remaining);
void rgnSearchProbeRelease(RgnSearchProbe* query);
"""


def render(frontend, query_header=QUERY_HEADER, registry_header=REGISTRY_HEADER):
    nodes, operations = declarations(frontend, query_header, registry_header)
    records, codecs = value_records(nodes)
    advance = advance_signature(operations["advance"])
    note = "// Generated from RGN C++ declarations. Private development probe.\n"
    return {
        "search_probe.h": note + '#ifndef RGN_TEST_SEARCH_PROBE_H\n#define RGN_TEST_SEARCH_PROBE_H\n'
        '#include <stdbool.h>\n#include <stddef.h>\n#include <stdint.h>\n'
        '#ifdef __cplusplus\nextern "C" {\n#endif\n'
        + records + ENTRIES + advance + ';\n#ifdef __cplusplus\n}\n#endif\n#endif\n',
        "search_probe_codec.h": note + '#pragma once\n#include "search_probe.h"\n'
        '#include <rgn/planning/search.h>\n#include <exception>\nnamespace search_probe {\n'
        + codecs + '}\n',
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    outputs = render(Frontend("clang++-22"))
    args.output.mkdir(parents=True, exist_ok=True)
    for name, contents in outputs.items():
        path = args.output / name
        data = contents.encode()
        if not path.exists() or path.read_bytes() != data:
            path.write_bytes(data)


if __name__ == "__main__":
    main()
