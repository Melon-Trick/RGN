"""Generate the private C projection used by the SearchChangeSet Rust probe."""
import argparse
from pathlib import Path

import change_contract as contract
from common import Frontend
from cpp_values import ValueGraph
import probe_exports

NATIVE_LIMITS = "rgn::SearchChangeLimits"
RECORDS = {contract.REVISION: "RgnChangeRevision", NATIVE_LIMITS: "RgnChangeLimits",
           contract.STATISTICS: "RgnChangeStatistics"}
STATUSES = {contract.BUILD_STATUS: ("RgnChangeBuildStatus", "rgnChangeBuild"),
            contract.PAGE_STATUS: ("RgnChangePageStatus", "rgnChangePage")}
SCALARS = {"std::size_t": "size_t", "std::uint64_t": "uint64_t"}


def model(frontend, header=contract.HEADER):
    selected = contract.declarations(header) | {NATIVE_LIMITS: header}
    nodes = ValueGraph(frontend, selected, (*SCALARS, contract.STATE_SPAN)).load().nodes
    contract.validate_page(frontend, header, nodes)
    return nodes


def representations(nodes):
    public = []
    codec = []
    for native, target in RECORDS.items():
        kind, fields = nodes[native]
        if kind != "record" or any(field_type not in SCALARS for _, field_type in fields):
            raise RuntimeError("Unclassified C record: " + native)
        members = "".join(f"    {SCALARS[field_type]} {name};\n" for name, field_type in fields)
        public.append(f"typedef struct {target} {{\n{members}}} {target};\n")
        if native != contract.STATISTICS:
            arguments = ", ".join(f"value.{name}" for name, _ in fields)
            codec.append(f"inline {native} decode({target} value) noexcept {{"
                         f" return {{{arguments}}}; }}\n")
        if native != NATIVE_LIMITS:
            arguments = ", ".join(f"value.{name}" for name, _ in fields)
            codec.append(f"inline {target} encode({native} value) noexcept {{"
                         f" return {{{arguments}}}; }}\n")
    for native, (target, prefix) in STATUSES.items():
        kind, names = nodes[native]
        if kind != "enum":
            raise RuntimeError("Unclassified C status: " + native)
        constants = [prefix + name[0].upper() + name[1:] for name in names]
        values = ",\n".join(f"    {name} = {index}" for index, name in enumerate(constants))
        public.append(f"typedef uint32_t {target};\nenum {{\n{values}\n}};\n")
        cases = "".join(f"    case {native}::{name}: return {constant};\n"
                        for name, constant in zip(names, constants, strict=True))
        codec.append(f"inline {target} encode({native} status) noexcept {{\n"
                     f"    switch(status) {{\n{cases}    }}\n    std::terminate();\n}}\n")
    return "".join(public), "".join(codec)


ENTRIES = """/* Handle arguments name a live owner. release accepts NULL. */
typedef struct RgnChangeHandle RgnChangeHandle;
typedef struct RgnChangeCreated {
    RgnChangeBuildStatus status;
    RgnChangeHandle* handle;
} RgnChangeCreated;
typedef struct RgnChangeInfo {
    RgnChangeRevision from, to;
    RgnChangeStatistics statistics;
} RgnChangeInfo;
typedef struct RgnChangeRead {
    RgnChangePageStatus status;
    uint64_t work;
    size_t written;
} RgnChangeRead;

size_t rgnChangeHandleBytes(void);
/* The input borrows count readable IDs for this call. NULL is valid for zero. */
RgnChangeCreated rgnChangeCreate(RgnChangeRevision from, RgnChangeRevision to,
                                const uint64_t* ids, size_t count, RgnChangeLimits limits,
                                size_t inputBytes, size_t maximumHandleBytes, uint64_t work);
/* A successful share publishes a distinct owner of the same directory. */
RgnChangeHandle* rgnChangeShare(const RgnChangeHandle* handle, size_t maximumHandleBytes);
void rgnChangeRelease(RgnChangeHandle* handle);
RgnChangeInfo rgnChangeInspect(const RgnChangeHandle* handle);
/* output owns capacity writable IDs. A refused read leaves it untouched. */
RgnChangeRead rgnChangeRead(const RgnChangeHandle* handle, size_t begin, size_t count,
                           uint64_t work, uint64_t* output, size_t capacity);
"""


def render(frontend, header=contract.HEADER, export_format=None):
    public, codec = representations(model(frontend, header))
    note = "// Generated from RGN C++ declarations. Private development probe.\n"
    outputs = {
        "changes_probe.h": note + '#ifndef RGN_TEST_CHANGES_PROBE_H\n#define RGN_TEST_CHANGES_PROBE_H\n'
        '#include <stddef.h>\n#include <stdint.h>\n'
        '#ifdef __cplusplus\nextern "C" {\n#endif\n'
        + public + ENTRIES + '#ifdef __cplusplus\n}\n#endif\n#endif\n',
        "changes_codec.h": note + '#pragma once\n#include "changes_probe.h"\n'
        f'#include <{contract.HEADER}>\n#include <exception>\nnamespace changes_probe {{\n'
        + codec + '}\n',
    }
    if export_format:
        outputs["probe." + export_format] = probe_exports.render(ENTRIES, "rgnChange", export_format)
    return outputs


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--clang", default="clang++-22")
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--export-format", choices=probe_exports.FORMATS)
    args = parser.parse_args()
    sources = render(Frontend(args.clang), export_format=args.export_format)
    args.output.mkdir(parents=True, exist_ok=True)
    for name, source in sources.items():
        path = args.output / name
        data = source.encode()
        if not path.exists() or path.read_bytes() != data:
            path.write_bytes(data)


if __name__ == "__main__":
    main()
