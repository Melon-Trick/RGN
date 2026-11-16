"""Project the replay cursor and its scoped authority loans into a private C probe."""
import argparse
from pathlib import Path

from common import Frontend
from cpp_callables import surface
from cpp_values import ValueGraph
import probe_exports

HEADER = "rgn/navigation/coordination_replay.h"
STATUS = "rgn::CoordinationReplayStatus"
SCALARS = {"std::size_t": "size_t", "std::uint32_t": "uint32_t"}

# Policy for the four operations. The span/pointer/reference forms determine
# which values are borrowed or provided by the fixture. New forms fail closed.
OPERATIONS = {
    "open": ("std::span<const CoordinationReplayInput>", "std::span<std::uint64_t>", "WorkBudget &"),
    "approve": (SCALARS, "const MovementExecution &", "const MovementObservation &", "WorkBudget &"),
    "settle": ("std::span<const MovementExecution *const>", "WorkBudget &"),
    "nextSlot": (),
}


def operations(frontend, header):
    owner = surface(frontend, "rgn::CoordinationReplay", header)
    public = [method for method in owner.methods if method.access == "public" and not method.deleted]
    selected = {method.name: method for method in public}
    if len(public) != len(OPERATIONS) or selected.keys() != OPERATIONS.keys() or owner.bases:
        raise RuntimeError("Unclassified replay operation")
    for name, forms in OPERATIONS.items():
        method = selected[name]
        if len(method.parameters) != len(forms):
            raise RuntimeError("Unclassified replay arity: " + name)
        for param, form in zip(method.parameters, forms, strict=True):
            if param.defaulted or (param.type not in form if isinstance(form, dict) else param.type != form):
                raise RuntimeError("Unclassified replay parameter: " + name)
        qualifiers = "const noexcept" if name == "nextSlot" else "noexcept"
        result = "std::size_t" if name == "nextSlot" else "CoordinationReplayStatus"
        arguments = ", ".join(param.type for param in method.parameters)
        if method.static or method.type != f"{result} ({arguments}) {qualifiers}":
            raise RuntimeError("Unclassified replay result: " + name)
    return selected


def projection(selected):
    member = selected["approve"].parameters[0]
    policy = {
        "open": "RgnReplayProbeStatus {name}(RgnReplayProbe* probe, "
                "const RgnReplayProbeAuthority* const* authorities, size_t count);",
        "approve": "RgnReplayProbeStatus {name}(RgnReplayProbe* probe, "
                   f"RgnReplayProbeMember {member.name or 'member'}, "
                   "const RgnReplayProbeAuthority* authority);",
        "settle": "RgnReplayProbeStatus {name}(RgnReplayProbe* probe, "
                  "const RgnReplayProbeAuthority* const* authorities, size_t count);",
        "nextSlot": "size_t {name}(const RgnReplayProbe* probe);",
    }
    return "\n".join(policy[name].format(name="rgnReplayProbe" + name[0].upper() + name[1:])
                     for name in OPERATIONS)


def emit(frontend, header, directory, export_format):
    selected = operations(frontend, header)
    values = ValueGraph(frontend, {STATUS: header}, ()).load()
    kind, enumerators = values.nodes[STATUS]
    if kind != "enum":
        raise RuntimeError("Expected native replay status")
    names = {name: "rgnReplayProbe" + name[0].upper() + name[1:] for name in enumerators}
    cases = ",\n".join(f"    {names[name]} = {index}" for index, name in enumerate(enumerators))
    member_type = SCALARS[selected["approve"].parameters[0].type]
    declarations = projection(selected) + """
RgnReplayProbe* rgnReplayProbeCreate(uint64_t work);
bool rgnReplayProbeDestroy(RgnReplayProbe* probe);
RgnReplayProbeAuthorityView rgnReplayProbeAuthority(const RgnReplayProbe* probe, size_t member);
RgnReplayProbeStatus rgnReplayProbeReadSlot(RgnReplayProbe* probe, size_t index, RgnReplayProbeSlot* output);
uint64_t rgnReplayProbeWork(const RgnReplayProbe* probe);
bool rgnReplayProbePrepare(RgnReplayProbe* probe);
bool rgnReplayProbeApply(RgnReplayProbe* probe, bool loseFinalReceipt);
bool rgnReplayProbeReconcile(RgnReplayProbe* probe, bool original);
void rgnReplayProbeRevise(RgnReplayProbe* probe);
bool rgnReplayProbeObserve(const RgnReplayProbe* probe, size_t member, RgnReplayProbeObserved* output);
"""
    bridge = f"""/* Generated from the native replay contract. Development probe only. */
#ifndef RGN_REPLAY_PROBE_H
#define RGN_REPLAY_PROBE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {{
#endif
typedef struct RgnReplayProbe RgnReplayProbe;
typedef struct RgnReplayProbeAuthority RgnReplayProbeAuthority;
typedef const RgnReplayProbeAuthority* RgnReplayProbeAuthorityView;
typedef {member_type} RgnReplayProbeMember;
typedef uint32_t RgnReplayProbeStatus;
enum {{
{cases}
}};
typedef struct RgnReplayProbeSlot {{
    uint64_t identity, revision, index;
    double begin, end;
    uint64_t firstProgress, secondProgress, movingMask;
}} RgnReplayProbeSlot;
typedef struct RgnReplayProbeObserved {{
    uint64_t body, effects;
    double time, x;
    bool owned;
}} RgnReplayProbeObserved;
{declarations}
#ifdef __cplusplus
}}
#endif
#endif
"""
    codec_cases = "\n".join(f"        case {STATUS}::{name}: return {names[name]};" for name in enumerators)
    codec = f"""// Generated native status projection.
#pragma once
#include "replay_probe.h"
#include <{HEADER}>
#include <exception>
inline RgnReplayProbeStatus encode({STATUS} status) noexcept {{
    switch (status) {{
{codec_cases}
    }}
    std::terminate();
}}
"""
    directory.mkdir(parents=True, exist_ok=True)
    outputs = {
        "replay_probe.h": bridge,
        "replay_probe_codec.h": codec,
        "probe." + export_format: probe_exports.render(declarations, "rgnReplayProbe", export_format),
    }
    for name, content in outputs.items():
        path = directory / name
        if not path.is_file() or path.read_text(encoding="utf-8") != content:
            path.write_text(content, encoding="utf-8", newline="\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--header", default=HEADER)
    parser.add_argument("--clang", default="clang++-22")
    parser.add_argument("--export-format", choices=probe_exports.FORMATS, required=True)
    args = parser.parse_args()
    emit(Frontend(args.clang), args.header, args.output, args.export_format)


if __name__ == "__main__":
    main()
