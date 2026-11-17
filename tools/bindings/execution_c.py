# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
"""Generate the installed C wire projection of native movement execution."""
import argparse

import c_values
from common import Frontend
from cpp_callables import surface
from cpp_values import ValueGraph

HEADER = "rgn/navigation/execution.h"
BUILDER = "rgn/movement/movement_builder.h"
GEOMETRY = "rgn/world/geometry.h"
SCALARS = {"bool": "bool", "double": "double", "int": "int32_t",
           "std::uint64_t": "uint64_t", "std::size_t": "size_t"}
INPUTS = ("MovementChecks", "MovementDescription", "MovementExecutionSettings",
          "MovementObservation", "MovementRequest", "ExecutionReceipt", "MovementBodyCheck",
          "MovementPoseSample", "MovementPrediction", "MovementSampleResult")
OUTPUTS = ("ExecutionUpdate", "MovementSampleResult", "MovementSampling", "MovementStatistics",
           "MovementRefusal", "MovementStatus", "MovementObservation")
MOVEMENT_TYPES = (
    "MovementChecks", "MovementRequest", "MovementState", "MovementObservation", "MovementBody",
    "MovementSupport", "MovementBodyCheck", "MovementCoverage", "MovementStatus", "MovementRefusal",
    "MovementProgram", "MovementContact", "MovementStatistics", "MovementSampleResult",
    "MovementSampling", "MovementSample", "MovementSampleContact", "MovementPoseSample",
    "MovementPrediction",
)
BUILDER_TYPES = (
    "MovementDescription", "MovementLimits", "MovementMetric", "MovementObjective",
    "EndpointSupport", "GravityTransfer", "MovementInterval",
)
EXECUTION_TYPES = (
    "MovementExecutionSettings", "ExecutionReceipt", "ExecutionReceiptStatus", "ExecutionProblem",
    "ExecutionIssue", "ExecutionUpdate", "ExecutionReport", "ExecutionEvent", "ExecutionPhase",
    "ExecutionAuthority", "ExecutionRecoveryReport", "RecoveryAction", "MovementPhasePolicyReport",
    "NavigationRecoverySettings", "RecoveryDeviationLimits", "RecoveryContinuation",
    "MovementCommandKind",
)
VIEWS = {
    "Aabb": (("minimum", "minimum"), ("maximum", "maximum")),
    "MovementCandidate": (("request", "request"), ("program", "program"),
                          ("sourceRevision", "sourceRevision"), ("modelRevision", "modelRevision")),
    "MovementEngagement": (("observation", "observation"), ("receiptSequence", "receiptSequence"),
                           ("remaining", "remaining")),
    "MovementCommand": tuple((name, name) for name in (
        "execution", "sequence", "kind", "before", "candidate", "begin", "end", "coordination",
        "regionalRevision", "regionalContinuation", "steeringBoundary", "phaseFinal",
        "releasesAtPhaseEnd")) + (("isFinal", "final"),),
}
DECLARATIONS = {
    **{"rgn::" + name: HEADER for name in MOVEMENT_TYPES + EXECUTION_TYPES},
    **{"rgn::" + name: BUILDER for name in BUILDER_TYPES},
    "rgn::Vec3": GEOMETRY,
    "rgn::SourceRevision": "rgn/support/source_revision.h",
}
OPTIONAL = "std::optional<"


def c_type(native):
    if native in SCALARS:
        return SCALARS[native]
    if native.startswith(OPTIONAL):
        inner = native[14:-1]
        name = "Double" if inner == "double" else c_type(inner).removeprefix("RgnExecution")
        return "RgnExecutionOptional" + name
    name = native.split("::")[-1]
    if name == "MovementExecutionSettings":
        return "RgnExecutionSettings"
    return "Rgn" + name if name.startswith("Execution") else "RgnExecution" + name


def decode(native):
    return "decode" + c_type(native).removeprefix("Rgn")


def transform(direction, native, value):
    if native in SCALARS:
        return value
    return f"{decode(native) if direction == 'decode' else 'encode'}({value})"


def view_fields(frontend, graph, header, native):
    source = {"Aabb": GEOMETRY}.get(native, header)
    owner = surface(frontend, "rgn::" + native, source)
    for field, getter in VIEWS[native]:
        method = owner.method(getter)
        result, _, qualifiers = method.type.partition("()")
        if (method.access != "public" or method.static or method.parameters
                or qualifiers != " const noexcept"):
            raise RuntimeError("Unclassified execution view accessor: " + native + "::" + getter)
        result = result.strip().removeprefix("const ").removesuffix(" &")
        yield field, getter, graph.qualify("rgn::" + result if result in VIEWS else result)


def reachable(nodes, roots):
    values = set()

    def visit(native):
        if native in SCALARS or native in values or native not in nodes and not native.startswith(OPTIONAL):
            return
        values.add(native)
        if native.startswith(OPTIONAL):
            visit(native[14:-1])
        elif nodes[native][0] == "record":
            for _, nested in nodes[native][1]:
                visit(nested)

    for root in roots:
        visit(root)
    return values


def value_projection(frontend, header):
    declarations = {name: header if source == HEADER else source for name, source in DECLARATIONS.items()}
    view_types = tuple("rgn::" + name for name in VIEWS)
    graph = ValueGraph(frontend, declarations, (*SCALARS, *view_types))
    inputs = tuple("rgn::" + name for name in INPUTS) + ("rgn::SourceRevision", "rgn::Vec3")
    outputs = tuple("rgn::" + name for name in OUTPUTS)
    views = {}
    for view in VIEWS:
        fields = list(view_fields(frontend, graph, header, view))
        views["rgn::" + view] = fields
        outputs += tuple(member_type for _, _, member_type in fields)
    for root in (*inputs, *outputs):
        graph.add(root)
    ins, outs = reachable(graph.nodes, inputs), reachable(graph.nodes, outputs)
    optionals = {native[14:-1]: native for native in ins | outs if native.startswith(OPTIONAL)}
    wire, codecs = [], []

    def add_optional(inner):
        if inner not in optionals:
            return
        native, projected = optionals[inner], c_type(optionals[inner])
        wire.append(c_values.record(projected, (("present", "bool"), ("value", c_type(inner)))))
        if native in outs:
            value = transform("encode", inner, "*value")
            codecs.append(f"inline {projected} encode(const {native}& value) noexcept {{ "
                          f"return {{value.has_value(), value ? {value} : {c_type(inner)}{{}}}}; }}\n")
        if native in ins:
            value = transform("decode", inner, "value.value")
            codecs.append(f"inline {native} {decode(native)}(const {projected}& value) {{ "
                          f"if (!value.present) return {{}}; return {value}; }}\n")

    for scalar in SCALARS:
        add_optional(scalar)
    for native, (kind, members) in graph.nodes.items():
        target = c_type(native)
        if kind == "enum":
            prefix = "rgn" + target.removeprefix("Rgn")
            declaration, encoder = c_values.status(native, target, prefix, members, unsigned_constants=True)
            wire.append(declaration)
            if native in outs:
                codecs.append(encoder)
            if native in ins:
                cases = "".join(f"case {prefix}{m[0].upper()}{m[1:]}: return {native}::{m};\n" for m in members)
                codecs.append(f"inline {native} {decode(native)}({target} value) {{\n"
                              f"switch (value) {{\n{cases}}}\n"
                              'throw std::invalid_argument("Unknown execution option");\n}\n')
        else:
            wire.append(c_values.record(target, ((name, c_type(t)) for name, t in members)))
            if native in outs:
                fields = ", ".join(transform("encode", t, f"value.{name}") for name, t in members)
                codecs.append(f"inline {target} encode(const {native}& value) noexcept {{ return {{{fields}}}; }}\n")
            if native in ins:
                fields = [transform("decode", t, f"value.{name}") for name, t in members]
                if native == "rgn::MovementExecutionSettings":
                    if [name for name, _ in members] != [
                        "positionTolerance", "velocityTolerance", "timeTolerance", "maximumStep",
                        "maximumSamplingBytes", "recovery",
                    ]:
                        raise RuntimeError("Unclassified execution settings constructor")
                    body = f"{native} result{{{', '.join(fields[:-1])}}}; result.recovery = {fields[-1]}; return result;"
                else:
                    body = f"return {{{', '.join(fields)}}};"
                codecs.append(f"inline {native} {decode(native)}(const {target}& value) {{ {body} }}\n")
        add_optional(native)
    for native, members in views.items():
        target = c_type(native)
        wire.append(c_values.record(target, ((name, c_type(t)) for name, _, t in members)))
        fields = ", ".join(transform("encode", t, f"value.{method}()") for _, method, t in members)
        codecs.append(f"inline {target} encode(const {native}& value) noexcept {{ return {{{fields}}}; }}\n")
    return "".join(wire), "".join(codecs)


ENTRIES = """typedef uint32_t RgnExecutionStatus;
#define rgnExecutionOk 0u
#define rgnExecutionInvalid 1u
#define rgnExecutionWrongThread 2u
#define rgnExecutionReentrant 3u
#define rgnExecutionUnresolved 4u
#define rgnExecutionAbsent 5u
#define rgnExecutionFailed 6u

typedef struct RgnExecutionHandle RgnExecutionHandle;
typedef uint64_t RgnExecutionScope;
typedef void (*RgnExecutionRetire)(void* state);
typedef bool (*RgnExecutionValidate)(void* state, RgnExecutionScope scope,
                                      const RgnExecutionMovementCandidate* candidate,
                                      RgnExecutionMovementBodyCheck* result);
typedef bool (*RgnExecutionSamplePose)(void* state, RgnExecutionScope scope,
                                        RgnExecutionSourceRevision model,
                                        const RgnExecutionMovementRequest* request, double elapsed,
                                        RgnExecutionMovementPoseSample* result);
typedef struct RgnExecutionHost {
    void* state;
    RgnExecutionRetire retire;
    RgnExecutionSourceRevision revision;
    RgnExecutionVec3 gravity;
    RgnExecutionValidate validate;
    RgnExecutionSamplePose samplePose;
} RgnExecutionHost;
typedef struct RgnExecutionSetup {
    RgnExecutionMovementDescription movement;
    RgnExecutionSourceRevision model;
    RgnExecutionSourceRevision execution;
    RgnExecutionMovementRequest request;
    RgnExecutionMovementChecks checks;
    RgnExecutionSettings settings;
    uint64_t work;
    size_t memoryBytes;
    size_t maximumHandleBytes;
} RgnExecutionSetup;
typedef struct RgnExecutionPreparation {
    RgnExecutionMovementStatus status;
    RgnExecutionMovementRefusal refusal;
    RgnExecutionMovementStatistics statistics;
} RgnExecutionPreparation;
typedef struct RgnExecutionProposal {
    RgnExecutionUpdate update;
    bool present;
    RgnExecutionMovementCommand command;
} RgnExecutionProposal;
typedef struct RgnExecutionBounds {
    RgnExecutionMovementStatus status;
    bool present;
    RgnExecutionAabb bounds;
} RgnExecutionBounds;
typedef struct RgnExecutionEngagementBounds {
    RgnExecutionBounds result;
    uint64_t work;
    size_t peakBytes;
} RgnExecutionEngagementBounds;

typedef struct RgnExecutionModelHandle RgnExecutionModelHandle;
typedef bool (*RgnExecutionModelPredict)(void*, RgnExecutionScope,
                                         const RgnExecutionMovementRequest*, RgnExecutionVec3,
                                         RgnExecutionMovementPrediction*);
typedef bool (*RgnExecutionModelSample)(void*, RgnExecutionScope,
                                        const RgnExecutionMovementCandidate*, double,
                                        RgnExecutionMovementSampleResult*);
typedef bool (*RgnExecutionModelBounds)(void*, RgnExecutionScope,
                                        const RgnExecutionMovementCandidate*, double, double,
                                        RgnExecutionBounds*);
typedef bool (*RgnExecutionModelAdvance)(void*, double, double);
typedef bool (*RgnExecutionModelRetarget)(void*, const RgnExecutionMovementCandidate*, double,
                                          const RgnExecutionMovementCandidate*);
typedef bool (*RgnExecutionModelCubic)(void*, const RgnExecutionMovementCandidate*,
                                       RgnExecutionCubicReference*);
typedef struct RgnExecutionModelHost {
    void* state;
    RgnExecutionRetire retire;
    RgnExecutionSourceRevision revision;
    RgnExecutionModelPredict predict;
    RgnExecutionModelSample sample;
    RgnExecutionModelBounds bounds;
    RgnExecutionModelAdvance advance;
    RgnExecutionModelRetarget retarget;
    RgnExecutionModelCubic cubic;
    bool passiveTranslation;
} RgnExecutionModelHost;
typedef struct RgnExecutionModelCreation {
    RgnExecutionMovementStatus status;
    size_t retainedBytes;
} RgnExecutionModelCreation;

/* State with a retire callback transfers even on refusal. A handle is confined
   to its creating thread, but catalogues and sessions pin the model. Callbacks
   must be synchronous and must not unwind. Retained bytes cover the handle and
   shared model allocation, excluding host state, quota owner and allocator metadata. */
RgnExecutionStatus rgnExecutionModelCreate(RgnExecutionModelHost host, size_t maximumBytes,
                                           RgnExecutionModelHandle** slot,
                                           RgnExecutionModelCreation* output);
RgnExecutionStatus rgnExecutionModelRelease(RgnExecutionModelHandle* owner);
/* Only a model sample with a physical world may read pose or metadata.
   Calls borrow the same operation and debit its work for each world query. */
bool rgnExecutionModelWorldPose(RgnExecutionScope scope, double elapsed,
                                RgnExecutionMovementPoseSample* output);
bool rgnExecutionModelWorldMetadata(RgnExecutionScope scope,
                                    RgnExecutionSourceRevision* revision, RgnExecutionVec3* gravity);

/* Compare the loaded ABI before calling other entries. */
uint64_t rgnExecutionAbiFingerprint(void);
size_t rgnExecutionHandleBytes(void);
/* A non-null host state with retire is consumed even on refusal. A null state
   is allowed. Slot must start null and is published only after preparation.
   Ok describes a valid call; preparation.status describes its native outcome.
   Callbacks are synchronous and must not unwind. Validation certifies the whole
   body and movement, even when it uses reference samples or bounds. */
RgnExecutionStatus rgnExecutionCreate(const RgnExecutionSetup* setup, RgnExecutionHost host,
                                      RgnExecutionHandle** slot, RgnExecutionPreparation* preparation);
/* Handle operations run on the owner thread outside callbacks. On a transport
   failure, outputs are untouched. Unresolved leaves the original slot live. */
RgnExecutionStatus rgnExecutionClose(RgnExecutionHandle** slot);
RgnExecutionStatus rgnExecutionReportState(RgnExecutionHandle* owner, RgnExecutionReport* report);
RgnExecutionStatus rgnExecutionPropose(RgnExecutionHandle* owner, const RgnExecutionMovementObservation* observation,
                                       double step, RgnExecutionProposal* proposal);
RgnExecutionStatus rgnExecutionPending(RgnExecutionHandle* owner, RgnExecutionMovementCommand* command);
RgnExecutionStatus rgnExecutionAcknowledge(RgnExecutionHandle* owner, const RgnExecutionReceipt* receipt,
                                           RgnExecutionUpdate* update);
RgnExecutionStatus rgnExecutionInterrupt(RgnExecutionHandle* owner, RgnExecutionUpdate* update);
RgnExecutionStatus rgnExecutionArrival(RgnExecutionHandle* owner, RgnExecutionMovementObservation* observation);
RgnExecutionStatus rgnExecutionStopped(RgnExecutionHandle* owner, RgnExecutionMovementObservation* observation);
/* Copy receipt-backed facts from the current active phase. The copy holds no model
   or authority. Absent leaves the output untouched. */
RgnExecutionStatus rgnExecutionEngagement(RgnExecutionHandle* owner, RgnExecutionMovementEngagement* output);
/* Query the reference envelope (without body extent) relative to the applied
   observation. The expected copy must identify the same live receipt. An absent
   or different receipt leaves output untouched. The query has its own work and
   scratch grant, and may call the model synchronously. */
RgnExecutionStatus rgnExecutionEngagementBoundsFor(RgnExecutionHandle* owner,
    const RgnExecutionMovementEngagement* expected, double begin, double end, uint64_t work,
    size_t scratchBytes, RgnExecutionEngagementBounds* output);
/* Update coherent physical metadata. This neither applies a command nor settles a receipt. */
RgnExecutionStatus rgnExecutionUpdateWorld(RgnExecutionHandle* owner, RgnExecutionSourceRevision revision,
                                           RgnExecutionVec3 gravity);
/* Sample a pending advance at a time within that command. This query spends only
   the separate sampling bounds supplied here and never publishes effects. */
RgnExecutionStatus rgnExecutionSamplePending(RgnExecutionHandle* owner, uint64_t sequence, double elapsed,
                                             uint64_t work, size_t bytes, RgnExecutionMovementSampling* output);
/* Only a live callback on its calling thread may spend work. Sample and bounds
   require the validation callback's trajectory. Invalid scope leaves outputs untouched. */
bool rgnExecutionConsume(RgnExecutionScope scope, uint64_t work);
bool rgnExecutionSample(RgnExecutionScope scope, double elapsed, RgnExecutionMovementSampleResult* output);
bool rgnExecutionBoundsFor(RgnExecutionScope scope, double begin, double end, RgnExecutionBounds* output);
"""


def render(frontend, header=HEADER):
    wire, codecs = value_projection(frontend, header)
    cubic = surface(frontend, "rgn::MovementCubicReference", header)
    if [(field.name, field.type) for field in cubic.fields] != [("controls", "std::array<Vec3, 4>")]:
        raise RuntimeError("Unclassified cubic reference representation")
    wire += c_values.record("RgnExecutionCubicReference",
                            (("controls[4]", "RgnExecutionVec3"),))
    fingerprint = c_values.fingerprint(wire + ENTRIES)
    note = "// Generated from RGN C++ declarations. Preliminary C ABI.\n"
    return {
        "execution.h": note + '#ifndef RGN_C_EXECUTION_H\n#define RGN_C_EXECUTION_H\n'
        '#include <stdbool.h>\n#include <stddef.h>\n#include <stdint.h>\n'
        f'#define rgnExecutionAbiFingerprintValue 0x{fingerprint}ULL\n'
        '#ifdef __cplusplus\nextern "C" {\n#endif\n'
        + wire + ENTRIES + '#ifdef __cplusplus\n}\n#endif\n#endif\n',
        "execution_codec.h": note + '#pragma once\n#include "execution.h"\n'
        f'#include <{header}>\n#include <{BUILDER}>\n'
        '#include <exception>\n#include <stdexcept>\nnamespace rgn_c::execution {\n' + codecs + '}\n',
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    c_values.package_arguments(parser)
    args = parser.parse_args()
    frontend = Frontend(args.clang, kernel_includes=args.kernel_include)
    outputs = render(frontend)
    c_values.write_projection(args.output, outputs, frontend, args.depfile)


if __name__ == "__main__":
    main()
