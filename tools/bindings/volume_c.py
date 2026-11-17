# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
"""Generate the C values for the native sparse Volume builder and point query."""
import argparse
from pathlib import Path

import c_values
from common import Frontend
from cpp_values import ValueGraph


HEADER = "rgn/world/volume.h"
AABB = "rgn::Aabb"
DECLARATIONS = {
    **{"rgn::" + name: HEADER for name in (
        "VolumeStatus", "VolumeRegion", "VolumeCheck", "VolumeSettings",
        "VolumeBuildLimits", "VolumeBuildInput", "VolumeBuildStatistics",
        "VolumeCellId", "VolumeCell", "VolumeQueryStatistics",
    )},
    AABB: "rgn/world/geometry.h",
    "rgn::Vec3": "rgn/world/geometry.h",
    "rgn::SourceRevision": "rgn/support/source_revision.h",
}
SCALARS = {"std::uint32_t": "uint32_t", "std::uint64_t": "uint64_t",
           "std::size_t": "size_t", "bool": "bool", "double": "double"}
WIRE_NAMES = {AABB: "RgnVolumeBounds", "rgn::Vec3": "RgnVolumePoint",
              "rgn::SourceRevision": "RgnVolumeRevision"}
DECODE_RECORDS = {
    "rgn::Vec3", "rgn::SourceRevision", "rgn::VolumeSettings", "rgn::VolumeBuildLimits",
}
ENCODE_RECORDS = {
    "rgn::Vec3", "rgn::VolumeBuildStatistics", "rgn::VolumeCellId",
    "rgn::VolumeCell", "rgn::VolumeQueryStatistics",
}
DECODE_ENUMS = {"rgn::VolumeStatus": "callbackFailure", "rgn::VolumeRegion": "unknown"}


def wire_type(native):
    return SCALARS.get(native) or WIRE_NAMES.get(native) or "Rgn" + native.removeprefix("rgn::")


def projection(frontend):
    graph = ValueGraph(frontend, DECLARATIONS, (*SCALARS, AABB))
    graph.add("rgn::Vec3")
    graph.load()
    wire, codecs = [], []
    for native, (kind, members) in graph.nodes.items():
        target = wire_type(native)
        if kind == "enum":
            # Both closed sets use uint32_t on the wire. Named decoders keep
            # these two domains distinct even when their C widths coincide.
            suffix = native.removeprefix("rgn::Volume")
            declaration, codec = c_values.status(
                native, target, "rgn" + target.removeprefix("Rgn"), members,
                unsigned_constants=True, invalid=DECODE_ENUMS[native],
                decode_name="decode" + suffix)
            wire.append(declaration)
            codecs.append(codec)
            continue
        fields = [(field, wire_type(value_type)) for field, value_type in members]
        wire.append(c_values.record(target, fields))
        if native in ENCODE_RECORDS:
            values = ", ".join(f"value.{field}" if field_type in SCALARS else f"encode(value.{field})"
                               for field, field_type in members)
            codecs.append(f"inline {target} encode(const {native}& value) noexcept {{ return {{{values}}}; }}\n")
        if native == "rgn::Vec3":
            wire.append(c_values.record("RgnVolumeBounds", (("minimum", target), ("maximum", target))))
            codecs.append("inline RgnVolumeBounds encode(const rgn::Aabb& value) noexcept { "
                          "return {encode(value.minimum()), encode(value.maximum())}; }\n")
        if native in DECODE_RECORDS:
            if any(value_type not in SCALARS for _, value_type in members):
                raise RuntimeError("Unclassified Volume input: " + native)
            arguments = ", ".join(f"value.{field}" for field, _ in members)
            codecs.append(f"inline {native} decode(const {target}& value) noexcept {{ "
                          f"return {native}{{{arguments}}}; }}\n")
    return "".join(wire), "".join(codecs)


ENTRIES = """typedef struct RgnVolumeHandle RgnVolumeHandle;
typedef uint64_t RgnVolumeScope;
typedef RgnVolumeRevision (*RgnVolumeGeometryRevision)(void*);
typedef bool (*RgnVolumeClassify)(void*, RgnVolumeScope, const RgnVolumeBounds*, RgnVolumeCheck*);
typedef struct RgnVolumeGeometry {
    /* The build borrows state during this call only. Both callbacks are synchronous.
       revision reports the actual geometry epoch and must be bounded and nonmutating. */
    void* state;
    RgnVolumeGeometryRevision revision;
    RgnVolumeClassify classify;
} RgnVolumeGeometry;
typedef struct RgnVolumeCreated {
    RgnVolumeStatus status;
    RgnVolumeHandle* handle;
    RgnVolumeBuildStatistics statistics;
} RgnVolumeCreated;
typedef struct RgnVolumeLocation {
    RgnVolumeStatus status;
    bool present;
    RgnVolumeCell cell;
    RgnVolumeQueryStatistics statistics;
} RgnVolumeLocation;

uint64_t rgnVolumeAbiFingerprint(void);
size_t rgnVolumeHandleBytes(void);
/* The input and geometry are borrowed. maximumHandleBytes bounds the handle
   object. The shared ownership control block and allocator metadata are separate.
   Native limits and statistics track the tree separately. */
RgnVolumeCreated rgnVolumeBuild(const RgnVolumeBuildInput* input, RgnVolumeSettings settings,
                               RgnVolumeBuildLimits limits, const RgnVolumeGeometry* geometry,
                               uint64_t work, size_t maximumHandleBytes);
/* The immutable handle can be shared for queries while its owner keeps it alive. */
RgnVolumeLocation rgnVolumeLocate(const RgnVolumeHandle* handle, RgnVolumePoint local, uint64_t work);
/* Only the active classify callback may debit its build grant. */
bool rgnVolumeConsume(RgnVolumeScope scope, uint64_t work);
void rgnVolumeRelease(RgnVolumeHandle* handle);
"""


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--clang", default="clang++-22")
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    wire, codecs = projection(Frontend(args.clang))
    fingerprint = c_values.fingerprint(wire + ENTRIES)
    note = "// Generated from RGN C++ declarations. Preliminary C ABI.\n"
    outputs = {
        "volume.h": note + '#ifndef RGN_VOLUME_H\n#define RGN_VOLUME_H\n'
        '#include <stdbool.h>\n#include <stddef.h>\n#include <stdint.h>\n'
        f'#define rgnVolumeAbiFingerprintValue 0x{fingerprint}ULL\n'
        '#ifdef __cplusplus\nextern "C" {\n#endif\n'
        + wire + ENTRIES + '#ifdef __cplusplus\n}\n#endif\n#endif\n',
        "volume_codec.h": note + '#pragma once\n#include "volume.h"\n'
        f'#include <{HEADER}>\n#include <exception>\nnamespace rgn_c::volume {{\n'
        + codecs + '}\n',
    }
    args.output.mkdir(parents=True, exist_ok=True)
    for name, source in outputs.items():
        path = args.output / name
        data = source.encode()
        if not path.exists() or path.read_bytes() != data:
            path.write_bytes(data)


if __name__ == "__main__":
    main()
