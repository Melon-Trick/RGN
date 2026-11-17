# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
"""Generate the installed C projection of the Recast Ground builder."""
import argparse
from pathlib import Path

import c_values
from common import Frontend
from cpp_values import ValueGraph


HEADER = "rgn/world/ground.h"
POINT = "rgn::Vec3"
DECLARATIONS = {
    **{"rgn::" + name: HEADER for name in (
        "GroundUpAxis", "GroundFrame", "GroundSettings", "GroundBuildLimits",
        "GroundBuildStatus", "GroundBuildStatistics",
    )},
    "rgn::Triangle": "rgn/world/geometry.h",
    POINT: "rgn/world/geometry.h",
}
SCALARS = {"std::size_t": "size_t", "std::uint64_t": "uint64_t", "double": "double",
           "float": "float", "int": "int32_t", "bool": "bool"}


def wire_type(native):
    if native == POINT:
        return "RgnExecutionVec3"
    if native == "rgn::Triangle":
        return "RgnGroundTriangle"
    return SCALARS.get(native, "Rgn" + native.removeprefix("rgn::"))


def decode(native, value):
    if native == POINT:
        return f"rgn_c::execution::decodeExecutionVec3({value})"
    return value if native in SCALARS else f"decode({value})"


def projection(frontend):
    graph = ValueGraph(frontend, DECLARATIONS, (*SCALARS, POINT)).load()
    wire, codecs = [], []
    for native, (kind, contents) in graph.nodes.items():
        target = wire_type(native)
        if kind == "enum":
            invalid = "positiveY" if native == "rgn::GroundUpAxis" else None
            declaration, codec = c_values.status(native, target, "rgn" + target.removeprefix("Rgn"),
                                                 contents, unsigned_constants=True, invalid=invalid)
            wire.append(declaration)
            codecs.append(codec)
            continue
        wire.append(c_values.record(target, ((field, wire_type(typ)) for field, typ in contents)))
        if native == "rgn::GroundBuildStatistics":
            params = ", ".join(f"value.{field}" for field, _ in contents)
            codecs.append(f"inline {target} encode(const {native}& value) noexcept {{ return {{{params}}}; }}\n")
        else:
            params = ", ".join(decode(typ, f"value.{field}") for field, typ in contents)
            codecs.append(f"inline {native} decode(const {target}& value) noexcept {{ return {{{params}}}; }}\n")
    return "".join(wire), "".join(codecs)


ENTRIES = """typedef struct RgnGroundHandle RgnGroundHandle;
typedef struct RgnGroundBuildSetup {
    const RgnGroundTriangle* triangles;
    size_t triangleCount;
    RgnGroundFrame frame;
    RgnExecutionAabb localBounds;
    RgnExecutionSourceRevision revision;
    RgnGroundSettings settings;
    RgnGroundBuildLimits limits;
    uint64_t work;
    size_t maximumAdapterBytes, maximumHandleBytes;
} RgnGroundBuildSetup;
typedef struct RgnGroundCreated {
    RgnGroundBuildStatus status;
    RgnGroundHandle* handle;
    RgnGroundBuildStatistics statistics;
} RgnGroundCreated;

uint64_t rgnGroundAbiFingerprint(void);
size_t rgnGroundHandleBytes(void);
/* Triangles are borrowed only for the build. The resulting mesh is immutable.
   Its topology does not certify body motion. The bridge cap excludes the
   shared owner control block and allocator metadata. */
RgnGroundCreated rgnGroundBuild(const RgnGroundBuildSetup* setup);
void rgnGroundRelease(RgnGroundHandle* handle);
"""


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--clang", default="clang++-22")
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    wire, codecs = projection(Frontend(args.clang))
    execution = (args.output / "execution.h").read_text(encoding="utf-8")
    fingerprint = c_values.fingerprint(wire + ENTRIES + execution)
    note = "// Generated from RGN C++ declarations. Preliminary C ABI.\n"
    outputs = {
        "ground.h": note + '#ifndef RGN_C_GROUND_H\n#define RGN_C_GROUND_H\n'
        '#include "execution.h"\n'
        f'#define rgnGroundAbiFingerprintValue 0x{fingerprint}ULL\n'
        '#ifdef __cplusplus\nextern "C" {\n#endif\n'
        + wire + ENTRIES + '#ifdef __cplusplus\n}\n#endif\n#endif\n',
        "ground_codec.h": note + '#pragma once\n#include "ground.h"\n#include "execution_codec.h"\n'
        f'#include <{HEADER}>\n#include <exception>\nnamespace rgn_c::ground {{\n'
        + codecs + '}\n',
    }
    for name, source in outputs.items():
        path = args.output / name
        data = source.encode()
        if not path.exists() or path.read_bytes() != data:
            path.write_bytes(data)


if __name__ == "__main__":
    main()
