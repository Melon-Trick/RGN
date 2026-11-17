# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
"""Project the navigation session onto the installed C package."""
import argparse

import c_values
from common import Frontend
from cpp_values import ValueGraph
from cpp_callables import surface


HEADER = "rgn/navigation/navigation.h"
COMPOSITION_HEADER = "rgn/navigation/source_composition.h"
SMOOTHING_HEADER = "rgn/motion/smoothing.h"
SCALARS = {"std::uint64_t": "uint64_t", "std::size_t": "size_t", "bool": "bool",
           "double": "double"}
EXTERNAL = {
    "rgn::SourceRevision": ("RgnSearchRevision", "search"),
    "rgn::SearchReport": ("RgnSearchReport", "search"),
    "rgn::SearchState": ("RgnSearchState", "search"),
    "rgn::SearchStatus": ("RgnSearchStatus", "search"),
    "rgn::SearchSourceStatus": ("RgnSearchSourceStatus", "search"),
    "rgn::MovementStatus": ("RgnExecutionMovementStatus", "execution"),
    "rgn::MovementRefusal": ("RgnExecutionMovementRefusal", "execution"),
    "rgn::Vec3": ("RgnExecutionVec3", "execution"),
    "rgn::SearchAction": ("RgnSearchAction", "search"),
    "std::optional<rgn::SearchAction>": ("RgnSearchOptionalAction", "search"),
    "rgn::MovementObservation": ("RgnExecutionMovementObservation", "execution"),
    "rgn::MovementState": ("RgnExecutionMovementState", "execution"),
    "std::string_view": ("RgnSessionKey", "session"),
}
NODES = {
    **{name: HEADER for name in (
        "NavigationProblem", "NavigationSessionPhase", "NavigationAdmissionStatus",
        "NavigationSessionRevisions", "NavigationStoppedDeparture", "SearchCreationStatus",
        "NavigationSmoothing",
        "NavigationFollowingReport",
    )},
    **{name: "rgn/planning/incremental_search.h" for name in (
        "IncrementalCreationStatus", "IncrementalSearchReport",
        "IncrementalSearchUpdate", "IncrementalUpdateStatus",
    )},
    **{name: "rgn/navigation/configuration.h" for name in (
        "ConfigurationStatus", "NavigationIncrementalResources",
    )},
    "NavigationIssue": HEADER,
    "NavigationSourceDomain": "rgn/navigation/domain.h",
    "CardinalAxis": "rgn/world/cardinal_rotation.h",
    "PathFollowingBuildStatistics": "rgn/navigation/path_following.h",
    **{name: COMPOSITION_HEADER for name in (
        "NavigationSourceCompositionLimits", "NavigationSourceCompositionStatistics",
        "NavigationSourcePort", "NavigationSourceTransfer",
    )},
    "VolumeMovementLimits": "rgn/planning/volume_movement.h",
    "VolumeMovementVariant": "rgn/planning/volume_movement.h",
    "GroundMovementLimits": "rgn/planning/ground_movement.h",
    "GroundMovementSettings": "rgn/planning/ground_movement.h",
    "MovementSequenceLimits": "rgn/movement/movement_sequence.h",
    "MovementSequenceStatistics": "rgn/movement/movement_sequence.h",
    **{name: "rgn/movement/movement_catalogue.h" for name in (
        "MovementCatalogueLimits", "MovementCatalogueStatus", "MovementCatalogueStatistics",
    )},
    **{name: SMOOTHING_HEADER for name in (
        "SmoothingNaturalSettings", "SmoothingGradientSettings", "SmoothingReport",
        "SmoothingStatistics",
    )},
}
VIEWS = {
    "NavigationSessionReport": (
        "phase", "problem", "search", "source", "initial", "terminal", "sequence", "planningWork",
        "peakPathBytes", "peakAssemblyBytes", "sourceResidentBytes", "sourcePeakBytes",
        "sourceControlBytes", "graphControlBytes", "controlBytes", "peakUpdateBytes",
        "canonicalStateCount", "stopConnectorCost",
    ),
    "NavigationSessionUpdate": ("search", "problem", "committed", "work"),
    "NavigationAdmission": ("status", "problem", "committed"),
}
ABI_DEPENDENCIES = ("changes", "search", "execution", "volume", "ground")
OPTIONAL_REPORT_FIELDS = {
    "std::optional<std::uint64_t>": ("RgnSessionOptionalCount", "std::uint64_t", "0"),
    "std::optional<double>": ("RgnSessionOptionalCost", "double", "0"),
    "std::optional<rgn::SourceRevision>": (
        "RgnSessionOptionalRevision", "rgn::SourceRevision", "rgn::SourceRevision{}"),
}
DECODE_RECORDS = {
    "rgn::NavigationSessionRevisions", "rgn::NavigationStoppedDeparture", "rgn::NavigationIncrementalResources",
    "rgn::VolumeMovementLimits", "rgn::VolumeMovementVariant", "rgn::MovementSequenceLimits",
    "rgn::MovementCatalogueLimits",
    "rgn::GroundMovementLimits", "rgn::GroundMovementSettings",
    "rgn::NavigationSourceCompositionLimits", "rgn::NavigationSourcePort",
    "rgn::NavigationSourceTransfer",
    "rgn::SmoothingNaturalSettings", "rgn::SmoothingGradientSettings",
}
DECODE_EXTERNAL = {
    "rgn::SourceRevision": "rgn_c::search::decode",
    "rgn::SearchState": "rgn_c::search::decode",
    "std::optional<rgn::SearchAction>": "rgn_c::search::decode",
    "rgn::Vec3": "rgn_c::execution::decodeExecutionVec3",
    "rgn::MovementObservation": "rgn_c::execution::decodeExecutionMovementObservation",
    "rgn::MovementState": "rgn_c::execution::decodeExecutionMovementState",
    "rgn::NavigationSourceDomain": "decodeSourceDomain",
    "std::string_view": "rgn_c::keyView",
}
REPORT_GROUPS = (
    ("@planning_report@", ("report",)),
    ("@advance_report@", ("advance",)),
    ("@execution_reports@", ("execution", "arrival", "stopped", "engagement")),
    ("@pending_report@", ("pending",)),
    ("@interruption_report@", ("requestInterruption",)),
)
REPORT_FORMS = {"report": "value", "advance": "value", "pending": "borrowed"}
REPORT_ARGUMENT_TYPES = {"std::uint32_t": "uint32_t", "std::uint64_t": "uint64_t"}
REPORT_RESULTS = {
    "NavigationSessionReport": ("RgnSessionReport", "session"),
    "ExecutionReport": ("RgnExecutionReport", "execution"),
    "MovementObservation": ("RgnExecutionMovementObservation", "execution"),
    "NavigationStop": ("RgnSessionStop", "session"),
    "MovementEngagement": ("RgnExecutionMovementEngagement", "execution"),
    "MovementCommand": ("RgnExecutionMovementCommand", "execution"),
    "ExecutionUpdate": ("RgnExecutionUpdate", "execution"),
}


def encode(value_type, value):
    if value_type in SCALARS:
        return value
    if value_type in EXTERNAL:
        return f"rgn_c::{EXTERNAL[value_type][1]}::encode({value})"
    return f"encode({value})"


def wire_type(native):
    if native in OPTIONAL_REPORT_FIELDS:
        return OPTIONAL_REPORT_FIELDS[native][0]
    if native in SCALARS:
        return SCALARS[native]
    if native in EXTERNAL:
        return EXTERNAL[native][0]
    name = native.removeprefix("rgn::")
    return "RgnSession" + name.removeprefix("NavigationSession").removeprefix("Navigation")


def projection(frontend):
    declarations = {"rgn::" + name: header for name, header in NODES.items()}
    declarations.update((name, HEADER) for name in EXTERNAL)
    graph = ValueGraph(frontend, declarations, (*SCALARS, *EXTERNAL)).load()
    for name, selected in VIEWS.items():
        native = "rgn::" + name
        fields = {field.name: field.type for field in surface(frontend, native, HEADER).fields
                  if field.access == "public"}
        graph.nodes[native] = ("record", [(field, graph.qualify(fields[field])) for field in selected])
    stop = surface(frontend, "rgn::NavigationStop", HEADER)
    stop_fields = [(field, graph.qualify(c_values.value_accessor(stop, field)))
                   for field in ("observation", "executionRevision")]
    stop_type = wire_type(stop.name)
    wire, codecs = [], []
    for native, (target, inner, fallback) in OPTIONAL_REPORT_FIELDS.items():
        wire.append(c_values.record(target, (("present", "bool"), ("value", wire_type(inner)))))
        value = encode(inner, f"value.value_or({fallback})")
        codecs.append(f"inline {target} encode(const {native}& value) noexcept {{ "
                      f"return {{value.has_value(), {value}}}; }}\n")
    for native, (kind, values) in graph.nodes.items():
        target = wire_type(native)
        if kind == "enum":
            decoders = {"rgn::NavigationSourceDomain": ("decodeSourceDomain", "ground"),
                        "rgn::CardinalAxis": ("decodeCardinalAxis", "positiveX")}
            decoder, fallback = decoders.get(native, ("decode", None))
            declaration, codec = c_values.status(
                native, target, "rgn" + target.removeprefix("Rgn"), values, unsigned_constants=True,
                invalid=fallback, decode_name=decoder)
            wire.append(declaration)
            codecs.append(codec)
            continue
        wire.append(c_values.record(target, ((field, wire_type(typ)) for field, typ in values)))
        if native in DECODE_RECORDS:
            args = ", ".join(f"value.{field}" if typ in SCALARS else
                             f"{DECODE_EXTERNAL[typ]}(value.{field})" for field, typ in values)
            signature = "" if any(typ == "std::string_view" for _, typ in values) else " noexcept"
            codecs.append(f"inline {native} decode(const {target}& value){signature} {{ return {{{args}}}; }}\n")
        if native not in DECODE_RECORDS or native == "rgn::NavigationSessionRevisions":
            args = ", ".join(encode(typ, f"value.{field}") for field, typ in values)
            codecs.append(f"inline {target} encode(const {native}& value) noexcept {{ return {{{args}}}; }}\n")
    wire.append(c_values.record(stop_type, ((field, wire_type(typ)) for field, typ in stop_fields)))
    fields = ", ".join(encode(typ, f"value.{field}()") for field, typ in stop_fields)
    codecs.append(f"inline {stop_type} encode(const {stop.name}& value) noexcept {{ return {{{fields}}}; }}\n")
    return "".join(wire), "".join(codecs)


KEY = """typedef struct RgnSessionKey {
    const char* bytes;
    size_t length;
} RgnSessionKey;
"""


ENTRIES = """typedef struct RgnSessionCatalogueHandle RgnSessionCatalogueHandle;
typedef struct RgnSessionProfileHandle RgnSessionProfileHandle;
typedef struct RgnSessionHandle RgnSessionHandle;
typedef struct RgnSessionCatalogueEntry {
    RgnSessionKey key;
    RgnExecutionSourceRevision model;
    RgnExecutionMovementDescription description;
    const double* durations;
    size_t durationCount;
    double maximumDistance;
    /* When present, borrows the opaque owner. A declarative velocity transfer
       cannot be combined with the model. Other description fields are ignored.
       The catalogue pins the model and matches its revision against model. */
    const RgnExecutionModelHandle* hostModel;
} RgnSessionCatalogueEntry;
typedef struct RgnSessionCatalogueSetup {
    const RgnSessionCatalogueEntry* entries;
    size_t count;
    RgnSearchRevision revision;
    RgnSessionMovementCatalogueLimits limits;
    uint64_t work;
    size_t maximumAdapterBytes, maximumHandleBytes;
} RgnSessionCatalogueSetup;
typedef struct RgnSessionCatalogueReport {
    RgnSessionMovementCatalogueStatus status;
    RgnSessionMovementCatalogueStatistics statistics;
} RgnSessionCatalogueReport;
typedef struct RgnSessionSmoothingSetup {
    const RgnSessionKey* passes;
    size_t passCount, maximumPasses;
    size_t maximumAttempts, maximumSpan, maximumModels, maximumFixedJunctions;
    size_t maximumScratchBytes, maximumOutputBytes;
    const RgnSessionSmoothingGradientSettings* gradient;
    const RgnSessionSmoothingNaturalSettings* natural;
} RgnSessionSmoothingSetup;
typedef struct RgnSessionFollowingSetup {
    RgnSessionKey strategy;
    const double* weights;
    size_t weightCount, maximumCandidates, maximumKeyBytes;
    double maximumSpeed, maximumAcceleration, arrivalRadius, slowingRadius;
    size_t maximumTerms, maximumSteeringScratchBytes;
    double lookAheadDistance, maximumPhaseCost;
    size_t maximumLookAheadPhases, maximumModels, maximumFixedJunctions;
    size_t maximumScratchBytes, maximumRecoveryPhases;
    size_t maximumPolicyBytes, maximumConfigurationBytes;
} RgnSessionFollowingSetup;
typedef struct RgnSessionProfileSetup {
    RgnSessionKey strategy;
    size_t maximumStrategyKeyBytes;
    RgnSearchRevision commonRevision, profileRevision, effectiveRevision;
    RgnSearchLimits search;
    RgnExecutionMovementChecks checks;
    RgnSessionMovementSequenceLimits sequence;
    RgnExecutionSettings execution;
    size_t maximumPathBytes;
    RgnSessionIncrementalResources incremental;
    const RgnSessionKey* selection;
    size_t selectionCount;
    RgnSessionMovementCatalogueLimits selectionLimits;
    uint64_t work;
    size_t maximumAdapterBytes, maximumHandleBytes;
    const RgnSessionSmoothingSetup* smoothing;
    const RgnSessionFollowingSetup* following;
} RgnSessionProfileSetup;
typedef struct RgnSessionProfileReport {
    RgnSessionConfigurationStatus status;
    RgnSessionMovementCatalogueStatus movementIssue;
} RgnSessionProfileReport;
typedef struct RgnSessionRequest {
    const RgnSessionProfileHandle* profile;
    RgnExecutionMovementBody body;
    RgnExecutionMovementState initial, terminal;
    RgnSessionRevisions revisions;
    uint64_t work;
    size_t memoryBytes, maximumHandleBytes;
} RgnSessionRequest;
typedef struct RgnSessionVolumeSetup {
    RgnSessionRequest request;
    RgnSessionVolumeMovementLimits sourceLimits;
    const RgnSessionVolumeMovementVariant* variants;
    size_t variantCount;
} RgnSessionVolumeSetup;
typedef struct RgnSessionGroundSetup {
    RgnSessionRequest request;
    RgnSessionGroundMovementSettings sampling;
    RgnSessionGroundMovementLimits sourceLimits;
} RgnSessionGroundSetup;
typedef struct RgnSessionGroundPoint {
    uint32_t polygon;
    RgnExecutionVec3 local, world;
    RgnExecutionSourceRevision topology;
} RgnSessionGroundPoint;
typedef uint64_t RgnSessionGroundScope;
typedef RgnExecutionSourceRevision (*RgnSessionGroundRevision)(void* state);
typedef RgnSearchSourceStatus (*RgnSessionGroundSample)(void* state, RgnSessionGroundScope scope,
                                                       const RgnSessionGroundPoint* point);
typedef struct RgnSessionGroundSampler {
    void* state;
    RgnExecutionRetire retire;
    RgnSessionGroundRevision revision;
    RgnSessionGroundSample sample;
} RgnSessionGroundSampler;
typedef struct RgnSessionCompositionGround {
    const RgnGroundHandle* mesh;
    RgnSessionGroundMovementSettings settings;
    RgnSessionGroundMovementLimits limits;
    const RgnSessionKey* movements;
    size_t movementCount;
} RgnSessionCompositionGround;
typedef struct RgnSessionCompositionVolume {
    const RgnVolumeHandle* volume;
    RgnSessionVolumeMovementLimits limits;
    const RgnSessionVolumeMovementVariant* variants;
    size_t variantCount;
    const RgnSessionKey* movements;
    size_t movementCount;
    RgnExecutionVec3 translation;
    bool useQuaternion;
    RgnSessionCardinalAxis x, y, z;
    double rotationScalar;
    RgnExecutionVec3 rotationVector;
    RgnExecutionOptionalDouble maximumPositionRoundTripError, maximumVelocityRoundTripError;
} RgnSessionCompositionVolume;
typedef struct RgnSessionCompositionSetup {
    RgnSessionRequest request;
    RgnSessionCompositionGround ground;
    RgnSessionCompositionVolume volume;
    const RgnSessionSourcePort* ports;
    size_t portCount;
    const RgnSessionSourceTransfer* transfers;
    size_t transferCount;
    RgnSessionSourceDomain initialDomain, terminalDomain;
    RgnSessionSourceCompositionLimits limits;
} RgnSessionCompositionSetup;
typedef struct RgnSessionPortCopy {
    RgnSearchRevision source;
    size_t count;
    RgnSearchCopyStatus status;
} RgnSessionPortCopy;
typedef struct RgnSessionPathCopy {
    RgnSessionRevisions revisions;
    size_t count, requiredTemporaryBytes;
    RgnSearchCopyStatus status;
} RgnSessionPathCopy;
typedef struct RgnSessionOpening {
    RgnSessionIncrementalCreationStatus strategy;
    RgnSessionProblem problem;
} RgnSessionOpening;
typedef struct RgnSessionDeparture {
    RgnSessionRevisions expected;
    RgnSearchRevision request;
    uint64_t work;
} RgnSessionDeparture;
typedef struct RgnSessionPreparedPhase {
    double begin, end;
    RgnExecutionMovementCandidate candidate;
} RgnSessionPreparedPhase;
typedef struct RgnSessionSmoothingInput {
    RgnSearchRevision input, output, permissions;
    const size_t* modelPhases;
    size_t modelCount;
    const size_t* fixedJunctions;
    size_t fixedCount;
    size_t maximumInputBytes;
    uint64_t work;
    bool allowReshape;
} RgnSessionSmoothingInput;
typedef struct RgnSessionFollowingInput {
    RgnSearchRevision input, permissions, policy;
    uint64_t episode;
    const size_t* modelPhases;
    size_t modelCount;
    const size_t* fixedJunctions;
    size_t fixedCount, maximumInputBytes, maximumControlBytes;
    uint64_t work;
} RgnSessionFollowingInput;
typedef struct RgnSessionFollowingAdmission {
    RgnSessionAdmission admission;
    bool hasFollowing;
    RgnSessionFollowingReport following;
    uint64_t work;
    size_t peakInputBytes, controlBytes;
} RgnSessionFollowingAdmission;

uint64_t rgnSessionAbiFingerprint(void);
size_t rgnSessionCatalogueHandleBytes(void);
size_t rgnSessionProfileHandleBytes(void);
size_t rgnSessionHandleBytes(void);
/* Inputs are borrowed for construction. Handles are confined to their opening
   thread. Published choices retain the selected native entries. */
RgnExecutionStatus rgnSessionCatalogueCreate(const RgnSessionCatalogueSetup* setup,
                                            RgnSessionCatalogueHandle** slot, RgnSessionCatalogueReport* output);
RgnExecutionStatus rgnSessionCatalogueRelease(RgnSessionCatalogueHandle* owner);
RgnExecutionStatus rgnSessionProfileCreate(const RgnSessionProfileSetup* setup,
                                          const RgnSessionCatalogueHandle* catalogue,
                                          RgnSessionProfileHandle** slot, RgnSessionProfileReport* output);
RgnExecutionStatus rgnSessionProfileRelease(RgnSessionProfileHandle* owner);
/* Sessions are confined to the opening thread. The pair transfers its states
   even on refusal once each nonnull state has a retire function and the states
   are distinct. Otherwise neither state transfers. Planning state
   must remain immutable. Volume, profile and variants are borrowed during
   the call; the session retains the native snapshots it uses. */
RgnExecutionStatus rgnSessionOpenVolume(const RgnSessionVolumeSetup* setup, const RgnVolumeHandle* volume,
                                       RgnExecutionHost current, RgnExecutionHost planning,
                                       RgnSessionHandle** slot, RgnSessionOpening* output);
/* Uses the same host-state transfer rule for all three descriptors. Revision
   reports the current sampling semantics without mutation. Samples emit world
   states synchronously and must stop when offer returns false. */
RgnExecutionStatus rgnSessionOpenGround(const RgnSessionGroundSetup* setup, const RgnGroundHandle* ground,
                                       RgnSessionGroundSampler sampler,
                                       RgnExecutionHost current, RgnExecutionHost planning,
                                       RgnSessionHandle** slot, RgnSessionOpening* output);
/* Same host-state transfer rule as Ground. Both geometry handles are required.
   Declarations and key bytes are borrowed and immutable through opening.
   Ground states use world coordinates; Volume states use local coordinates.
   Transfers index declared ports. The sampler belongs to this request body. */
RgnExecutionStatus rgnSessionOpenComposition(const RgnSessionCompositionSetup* setup,
                                            RgnSessionGroundSampler sampler, RgnExecutionHost current,
                                            RgnExecutionHost planning, RgnSessionHandle** slot,
                                            RgnSessionOpening* output);
bool rgnSessionGroundOffer(RgnSessionGroundScope scope, const RgnExecutionMovementState* state);
bool rgnSessionGroundConsume(RgnSessionGroundScope scope, uint64_t work);
@planning_report@
RgnExecutionStatus rgnSessionCompositionStatistics(RgnSessionHandle* owner,
                                                   RgnSessionSourceCompositionStatistics* output);
@copy_source_ports@
@advance_report@
/* Cancel planning and discard its proposal. The admitted authority and pending receipt remain live. */
RgnExecutionStatus rgnSessionCancel(RgnSessionHandle* owner, RgnSessionReport* output);
/* Copy ready preparation facts. Ordinals are valid only for the expected
   sequence revision. Absent leaves output untouched. */
RgnExecutionStatus rgnSessionPreparedRevision(RgnSessionHandle* owner, RgnSearchRevision* output);
RgnExecutionStatus rgnSessionCopyPreparedPhase(RgnSessionHandle* owner, RgnSearchRevision expected,
                                               size_t index, RgnSessionPreparedPhase* output);
/* Execute the configured builtin chain on the prepared proposal. Inputs
   remain borrowed. Ordinals authorize only models from the exact sequence.
   The per-call work limit covers conversion and native smoothing. */
RgnExecutionStatus rgnSessionSmooth(RgnSessionHandle* owner, const RgnSessionSmoothingInput* setup,
                                   RgnSessionSmoothing* output);
/* planning transfers one new independent immutable host state. The change set
   is borrowed through this call. A committed update retains its own grant. */
RgnExecutionStatus rgnSessionUpdate(RgnSessionHandle* owner, RgnExecutionHost planning,
                                   const RgnChangeHandle* changes, RgnSearchRevision request,
                                   uint64_t work, RgnSessionUpdate* output);
/* Same transfer and grant rules as rgnSessionUpdate. Commit the changes and
   canonical start together, when the strategy accepts a new start. */
RgnExecutionStatus rgnSessionUpdateFrom(RgnSessionHandle* owner, RgnExecutionHost planning,
                                       const RgnChangeHandle* changes, RgnSearchState initial,
                                       RgnSearchRevision request, uint64_t work, RgnSessionUpdate* output);
/* expected must match the current source, graph and request. A refusal leaves
   the existing episode grant in place. The new grant is retained on commit. */
RgnExecutionStatus rgnSessionReanchor(RgnSessionHandle* owner, const RgnSessionDeparture* departure,
                                     RgnSearchState initial, RgnSessionUpdate* output);
/* Requires the session's applied stop and an unowned observation. An off-graph
   start requires a physically validated connector. Admission remains separate. */
RgnExecutionStatus rgnSessionReanchorFromStop(RgnSessionHandle* owner, const RgnSessionDeparture* departure,
                                             const RgnSessionStoppedDeparture* stopped, RgnSessionUpdate* output);
/* A ready report describes the whole path even when capacity or the temporary
   byte cap is short. The cap covers only native bridge staging in the session
   PMR; solver scratch retains its own limits. The steps and report must be
   disjoint. Overlap is invalid before any writes. Other refusals write no steps.
   A copy uses the retained planning grant. */
RgnExecutionStatus rgnSessionCopyPath(RgnSessionHandle* owner, RgnSearchStep* output, size_t capacity,
                                     size_t maximumTemporaryBytes, RgnSessionPathCopy* report);
RgnExecutionStatus rgnSessionPublishWorld(RgnSessionHandle* owner, RgnExecutionSourceRevision revision,
                                         RgnExecutionVec3 gravity);
/* Admission grants an authority. It does not apply commands to the host. */
RgnExecutionStatus rgnSessionAdmit(RgnSessionHandle* owner, RgnSearchRevision execution, uint64_t work,
                                  RgnSessionAdmission* output);
/* Admit the prepared guide with the configured linear following policy.
   The exact guide revision and episode authorize its model ordinals.
   Native commit retains this grant for commands and receipts. */
RgnExecutionStatus rgnSessionFollow(RgnSessionHandle* owner, RgnSearchRevision execution,
                                    const RgnSessionFollowingInput* setup,
                                    RgnSessionFollowingAdmission* output);
@execution_reports@
/* Same live receipt and reference bounds contract as rgnExecutionEngagement. */
RgnExecutionStatus rgnSessionEngagementBoundsFor(RgnSessionHandle* owner,
    const RgnExecutionMovementEngagement* expected, double begin, double end, uint64_t work,
    size_t scratchBytes, RgnExecutionEngagementBounds* output);
RgnExecutionStatus rgnSessionPropose(RgnSessionHandle* owner, const RgnExecutionMovementObservation* observation,
                                    double step, RgnExecutionProposal* output);
@pending_report@
RgnExecutionStatus rgnSessionSamplePending(RgnSessionHandle* owner, uint64_t sequence, double elapsed,
                                          uint64_t work, size_t memoryBytes, RgnExecutionMovementSampling* output);
RgnExecutionStatus rgnSessionAcknowledge(RgnSessionHandle* owner, const RgnExecutionReceipt* receipt,
                                        RgnExecutionUpdate* output);
@interruption_report@
/* Unsettled effects keep the session and its grants alive. */
RgnExecutionStatus rgnSessionClose(RgnSessionHandle** slot);
"""


REPORT_COMMENTS = {
    "arrival": "/* Copies the last confirmed arrival of the current authority, if any. */\n",
    "stopped": "/* Copy facts of an applied interruption from the current session authority.\n"
               "   The output confers no grant. Absent leaves it untouched; reanchoring\n"
               "   validates the departure against the live owner and world again. */\n",
    "engagement": "/* Same live receipt contract as rgnExecutionEngagement. */\n",
}


def session_reports(frontend, header=HEADER, groups=REPORT_GROUPS):
    owner = surface(frontend, "rgn::NavigationSession", header)
    entries = ENTRIES.replace("@copy_source_ports@", source_ports(owner.method("sourcePorts")))
    definitions = []
    for placeholder, names in groups:
        declarations = []
        for name in names:
            declaration, definition = session_report(owner.method(name))
            declarations.append(REPORT_COMMENTS.get(name, "") + declaration)
            definitions.append(definition)
        entries = entries.replace(placeholder, "\n".join(declarations))
    source = ('#include "execution_boundary.h"\n#include "session_codec.h"\n'
              '#include "session_handle.h"\n\n' + "\n\n".join(definitions) + "\n")
    return entries, source


def source_ports(method):
    if (method.type != "std::span<const SearchState> () const noexcept" or method.parameters
            or method.access != "public" or method.static or not method.declared_virtual
            or method.deleted):
        raise RuntimeError("Unclassified session borrow: sourcePorts")
    return """/* Copies the prior immutable port IDs in declaration order. The array and report
   must be disjoint. Short capacity reports the required count and source
   without writing IDs. No callbacks or grant. */
RgnExecutionStatus rgnSessionCopySourcePorts(RgnSessionHandle* owner, RgnSearchState* ports,
                                           size_t capacity, RgnSessionPortCopy* output);"""


def session_report(method):
    result, separator, signature = method.type.partition("(")
    result = result.rstrip()
    form = "value"
    native_result = result
    if result.startswith("std::optional<") and result.endswith(">"):
        form = "optional"
        native_result = result[len("std::optional<"):-1]
    elif result.startswith("const ") and result.endswith(" *"):
        form = "borrowed"
        native_result = result[len("const "):-len(" *")]
    # The only admitted borrow is copied before leaving this call. An interruption
    # mutates the same authority and may return no update. Qualifier changes are errors.
    advance = method.name == "advance"
    parameters = method.parameters
    native_args = ", ".join(parameter.type for parameter in parameters)
    suffix = "" if advance else " const noexcept"
    if method.name == "requestInterruption":
        suffix = " noexcept"
    if (not separator or signature != native_args + ")" + suffix or method.access != "public"
            or method.static or not method.declared_virtual or native_result not in REPORT_RESULTS
            or len(parameters) != int(advance) or form != REPORT_FORMS.get(method.name, "optional")
            or (form == "borrowed" and native_result != "MovementCommand")
            or any(parameter.type not in REPORT_ARGUMENT_TYPES or parameter.defaulted
                   or not parameter.name or parameter.name in {"owner", "output"} for parameter in parameters)):
        raise RuntimeError("Unclassified session report: " + method.name)
    output, codec = REPORT_RESULTS[native_result]
    endpoint = "interrupt" if method.name == "requestInterruption" else method.name
    name = "rgnSession" + endpoint[0].upper() + endpoint[1:]
    args = ["RgnSessionHandle* owner"]
    args.extend(f"{REPORT_ARGUMENT_TYPES[parameter.type]} {parameter.name}" for parameter in parameters)
    args.append(f"{output}* output")
    declaration = f"RgnExecutionStatus {name}({', '.join(args)})"
    expression = f"owner->session->{method.name}({', '.join(parameter.name for parameter in parameters)})"
    body = ["    if (const auto status = rgn_c::access(owner); status != rgnExecutionOk)",
            "        return status;", "    if (!output)", "        return rgnExecutionInvalid;"]
    if advance:
        body.extend(("    return rgn_c::call([&] {", f"        *output = rgn_c::{codec}::encode({expression});",
                     "        return rgnExecutionOk;", "    });"))
    else:
        if form != "value":
            binding = "const auto*" if form == "borrowed" else "const auto"
            body.extend((f"    {binding} result = {expression};", "    if (!result)",
                         "        return rgnExecutionAbsent;"))
            expression = "*result"
        body.extend((f"    *output = rgn_c::{codec}::encode({expression});", "    return rgnExecutionOk;"))
    return declaration + ";", declaration + " {\n" + "\n".join(body) + "\n}"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    c_values.package_arguments(parser)
    args = parser.parse_args()
    frontend = Frontend(args.clang, kernel_includes=args.kernel_include)
    wire, codecs = projection(frontend)
    entries, reports = session_reports(frontend)
    fingerprint = c_values.fingerprint(KEY + wire + entries)
    # Include every C family that contributes values or handles to this ABI.
    for family in ABI_DEPENDENCIES:
        fingerprint = c_values.fingerprint(fingerprint + (args.output / (family + ".h")).read_text(encoding="utf-8"))
    note = "// Generated from RGN C++ declarations. Preliminary C ABI.\n"
    includes = "".join(f'#include "{family}.h"\n' for family in ABI_DEPENDENCIES)
    outputs = {
        "session.h": note + '#ifndef RGN_SESSION_H\n#define RGN_SESSION_H\n'
        + includes + f'#define rgnSessionAbiFingerprintValue 0x{fingerprint}ULL\n'
        '#ifdef __cplusplus\nextern "C" {\n#endif\n'
        + KEY + wire + entries + '#ifdef __cplusplus\n}\n#endif\n#endif\n',
        "session_codec.h": note + '#pragma once\n#include "session.h"\n'
        f'#include <{HEADER}>\n#include "execution_codec.h"\n#include "search_codec.h"\n#include "session_input.h"\n'
        '#include <exception>\nnamespace rgn_c::session {\n' + codecs + '}\n',
        "session_reports.cpp": note + reports,
    }
    c_values.write_projection(args.output, outputs, frontend, args.depfile)


if __name__ == "__main__":
    main()
