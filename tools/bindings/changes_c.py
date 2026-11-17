"""Generate the installable SearchChangeSet C projection and private codec."""
import argparse
import hashlib
from pathlib import Path
import re

import c_values
import change_contract as contract
import probe_exports
from common import Frontend
from cpp_callables import surface
from cpp_values import ValueGraph

NATIVE_LIMITS = "rgn::SearchChangeLimits"
RECORDS = {contract.REVISION: "RgnChangeRevision", NATIVE_LIMITS: "RgnChangeLimits",
           contract.STATISTICS: "RgnChangeStatistics"}
STATUSES = {contract.BUILD_STATUS: ("RgnChangeBuildStatus", "rgnChangeBuild"),
            contract.PAGE_STATUS: ("RgnChangePageStatus", "rgnChangePage")}
SCALARS = {"std::size_t": "size_t", "std::uint64_t": "uint64_t"}
RANGE_SCALARS = {"std::size_t": "size_t", "std::uint32_t": "uint32_t"}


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
        public.append(c_values.record(target, ((name, SCALARS[value_type]) for name, value_type in fields)))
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
        declaration, conversion = c_values.status(native, target, prefix, names, unsigned_constants=True)
        public.append(declaration)
        codec.append(conversion)
    return "".join(public), "".join(codec)


def read_range(frontend, header):
    name = "rgn::readSearchChangePage"
    live = [node for node in frontend.matching_declarations(name, header)
            if node["kind"] == "FunctionDecl" and not node.get("explicitlyDeleted")]
    if len(live) != 1:
        raise RuntimeError("Expected one live native page reader: " + name)
    declaration, = live
    parameters = [part for part in declaration["inner"] if part["kind"] == "ParmVarDecl"]
    types = [part["type"]["qualType"] for part in parameters]
    if (len(types) != 5 or types[0] != "const SearchChangeSet &"
            or types[3:] != ["WorkBudget &", "std::size_t"]
            or any("init" in part for part in parameters)
            or declaration["type"]["qualType"] != f"SearchChangePage ({', '.join(types)}) noexcept"):
        raise RuntimeError("Unclassified page reader ownership or budget")
    if any(typ not in RANGE_SCALARS for typ in types[1:3]):
        raise RuntimeError("Unclassified page reader range scalar")
    return tuple(RANGE_SCALARS[typ] for typ in types[1:3])


def build_arguments(frontend, header):
    builder = surface(frontend, "rgn::SearchChangeSetBuilder", header)
    method = builder.method("build")
    forms = ("SourceRevision", "SourceRevision", "SearchChangeLimits", "WorkBudget &",
             "std::pmr::memory_resource &")
    if (method.access != "public" or method.static
            or tuple(part.type for part in method.parameters) != forms
            or any(part.defaulted for part in method.parameters)
            or method.type != f"SearchChangeBuild ({', '.join(forms)}) const"):
        raise RuntimeError("Unclassified change builder contract")
    return tuple(RECORDS["rgn::" + part.type] for part in method.parameters[:3])


def inspect_fields(frontend, header):
    owner = surface(frontend, "rgn::SearchChangeSet", header)
    for name in ("from", "to", "statistics"):
        method = owner.method(name)
        typename = method.type.removesuffix(" () const noexcept")
        target = RECORDS.get("rgn::" + typename)
        if method.access != "public" or method.static or method.parameters or target is None:
            raise RuntimeError("Unclassified change inspection: " + name)
        yield name, target


def entries(frontend, header):
    begin, count = read_range(frontend, header)
    from_type, to_type, limits = build_arguments(frontend, header)
    info = c_values.record("RgnChangeInfo", inspect_fields(frontend, header))
    # WorkBudget, the destination span and immutable ownership have distinct
    # C representations. The policy keeps the bridge's own caps explicit.
    return f"""/* Check the loaded contract before using records or handles. */
uint64_t rgnChangeAbiFingerprint(void);

/* Handle arguments name a live owner on its owner thread. release accepts NULL. */
typedef struct RgnChangeHandle RgnChangeHandle;
typedef struct RgnChangeCreated {{
    RgnChangeBuildStatus status;
    RgnChangeHandle* handle;
}} RgnChangeCreated;
{info}typedef {begin} RgnChangeIndex;
typedef {count} RgnChangeCount;
typedef struct RgnChangeRead {{
    RgnChangePageStatus status;
    uint64_t work;
    size_t written;
}} RgnChangeRead;

size_t rgnChangeHandleBytes(void);
/* The input borrows count readable IDs for this call. NULL is valid for zero. */
RgnChangeCreated rgnChangeCreate({from_type} from, {to_type} to,
                                const uint64_t* ids, size_t count, {limits} limits,
                                size_t inputBytes, size_t maximumHandleBytes, uint64_t work);
/* A successful share publishes a distinct owner of the same directory. */
RgnChangeHandle* rgnChangeShare(const RgnChangeHandle* handle, size_t maximumHandleBytes);
void rgnChangeRelease(RgnChangeHandle* handle);
RgnChangeInfo rgnChangeInspect(const RgnChangeHandle* handle);
/* output owns capacity writable IDs. A refused read leaves it untouched. */
RgnChangeRead rgnChangeRead(const RgnChangeHandle* handle, RgnChangeIndex begin, RgnChangeCount count,
                           uint64_t work, uint64_t* output, size_t capacity);
"""


def render(frontend, header=contract.HEADER, export_format=None):
    public, codec = representations(model(frontend, header))
    declarations = entries(frontend, header)
    # Match the wire declarations for this preview. Documentation and private
    # codec formatting do not change the fingerprint.
    wire = re.sub(r"/\*.*?\*/", "", public + declarations, flags=re.DOTALL)
    fingerprint = hashlib.sha256(" ".join(wire.split()).encode()).hexdigest()[:16]
    note = "// Generated from RGN C++ declarations. Preliminary C ABI.\n"
    outputs = {
        "changes.h": note + '#ifndef RGN_CHANGES_H\n#define RGN_CHANGES_H\n'
        '#include <stddef.h>\n#include <stdint.h>\n'
        f'#define rgnChangeAbiFingerprintValue 0x{fingerprint}ULL\n'
        '#ifdef __cplusplus\nextern "C" {\n#endif\n'
        + public + declarations + '#ifdef __cplusplus\n}\n#endif\n#endif\n',
        "changes_codec.h": note + '#pragma once\n#include "changes.h"\n'
        f'#include <{header}>\n#include <exception>\nnamespace rgn_c {{\n'
        + codec + '}\n',
    }
    if export_format:
        outputs["changes." + export_format] = probe_exports.render(declarations, "rgnChange", export_format)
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
