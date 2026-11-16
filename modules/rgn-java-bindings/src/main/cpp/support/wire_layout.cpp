// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../motion/smoothing/registry_wire.h"
#include "../motion/steering/fixed_wire.h"
#include "../navigation/field/table_wire.h"
#include "../transport/navigation.h"
#include <algorithm>

// Each layout has a fixed number of fields. Computing it takes O(1) time and
// space and preserves C record padding in the compatibility byte counters.
namespace {
constexpr auto fieldObservationBytes =
    sizeof(RgnObservation) + sizeof(RgnSteeringEpoch) + sizeof(RgnRevision);
// A field result carries either a drive or a plane correction, then the
// work counter, issue and presence flag. Destination reads use the same width.
constexpr auto fieldReportBytes =
    std::max(sizeof(RgnSteeringDrive), sizeof(RgnSteeringPlaneCorrection)) + sizeof(uint64_t)
    + sizeof(RgnSteeringIssue) + sizeof(uint32_t);
}

namespace rgn_java::destination {
namespace {
constexpr auto counterBytes = sizeof(uint64_t);
constexpr auto flagBytes = sizeof(uint32_t);
constexpr auto revisionBytes = sizeof(RgnRevision);
constexpr auto lookupBytes = 3 * counterBytes + 2 * flagBytes;
static_assert(sizeof(RgnRevisableGraph) % alignof(uint64_t) == 0);
}
TableWireLayout tableWireLayout() noexcept {
    // Input carries the graph, limits, destination and work. The report carries
    // the graph revision, three counters, traversal, four memory counters and two flags.
    constexpr auto inputBytes =
        sizeof(RgnRevisableGraph) + sizeof(RgnSearchLimits) + 2 * counterBytes;
    constexpr auto reportBytes =
        revisionBytes + sizeof(RgnSearchStatistics) + (3 + 4) * counterBytes + 2 * flagBytes;
    return {{revisionBytes,
             sizeof(RgnRevisableGraph),
             sizeof(uint64_t) + sizeof(void*),
             sizeof(RgnSearchPresence),
             sizeof(RgnSearchBound),
             sizeof(uint32_t),
             sizeof(RgnSearchArc)},
            inputBytes,
            sizeof(void*),
            reportBytes,
            lookupBytes};
}
PhysicalWireLayout physicalWireLayout() noexcept {
    // Source/graph/world revisions, four setup counters, three memory triples,
    // and owner bytes. The state result adds work, scratch peak and two flags.
    constexpr auto reportBytes = 3 * revisionBytes + (4 + 3 * 3 + 1) * counterBytes;
    constexpr auto stateBytes = sizeof(RgnState) + 2 * counterBytes + 2 * flagBytes;
    return {sizeof(RgnGroundInput) + sizeof(RgnGroundHost) + sizeof(RgnSessionRevisions)
                + reportBytes + sizeof(void*),
            sizeof(RgnTriangle),
            sizeof(RgnMove),
            sizeof(RgnVolumeInput) + sizeof(RgnVolumeHost) + sizeof(RgnSessionRevisions)
                + reportBytes + sizeof(void*),
            sizeof(RgnVolumeVariant),
            sizeof(RgnVolumeMove),
            stateBytes,
            fieldObservationBytes,
            fieldReportBytes};
}
}

namespace rgn_java::steering {
FieldWireLayout fieldWireLayout() noexcept {
    // Optional samples use a presence flag and one reserved word. Climb adds
    // a movement revision with the same two words to the observed surface.
    constexpr auto optionalBytes = 2 * sizeof(uint32_t);
    constexpr auto vectorBytes = sizeof(RgnVec3);
    constexpr auto surfaceBytes = fieldObservationBytes + sizeof(uint64_t) + vectorBytes;
    return {fieldObservationBytes,
            fieldReportBytes,
            fieldObservationBytes + vectorBytes + optionalBytes,
            surfaceBytes,
            fieldObservationBytes + 2 * vectorBytes + optionalBytes,
            vectorBytes + 2 * sizeof(double),
            surfaceBytes + sizeof(RgnRevision) + optionalBytes,
            sizeof(RgnRevision)};
}

SideWireLayout sideWireLayout() noexcept {
    // The guide carries the expected stamp and two side words. Passing adds
    // two body observations, two bounds, the epoch and two scalar settings.
    constexpr auto guideBytes = sizeof(RgnSteeringFrame) + sizeof(RgnSteeringEpoch)
                                + sizeof(RgnRevision) + 2 * sizeof(double) + 2 * sizeof(uint32_t);
    constexpr auto reportBytes = sizeof(RgnSteeringPlaneCorrection) + sizeof(uint64_t)
                                 + sizeof(RgnSteeringIssue) + sizeof(uint32_t);
    constexpr auto passingBytes = 2 * (sizeof(RgnObservation) + sizeof(RgnBounds) + sizeof(double))
                                  + sizeof(RgnSteeringEpoch);
    return {guideBytes, reportBytes, passingBytes};
}

SectionWireLayout sectionWireLayout() noexcept {
    constexpr auto stampBytes = sizeof(RgnSteeringEpoch) + sizeof(RgnRevision);
    constexpr auto vectorBytes = sizeof(RgnVec3);
    // A section report adds the linear key and optional normal to an owned target report.
    constexpr auto reportBytes = sizeof(RgnSteeringTargetReport) + sizeof(RgnSteeringKey)
                                 + sizeof(RgnSteeringPlaneCorrection) + 2 * sizeof(uint32_t);
    return {sizeof(RgnSteeringFrame) + 3 * sizeof(double),
            sizeof(RgnBounds) + vectorBytes + stampBytes,
            stampBytes + vectorBytes + sizeof(double) + sizeof(uint64_t),
            reportBytes};
}

TargetWireLayout targetWireLayout() noexcept {
    return {sizeof(RgnSteeringLeadReport),
            sizeof(RgnSteeringInterceptionReport),
            sizeof(RgnSteeringTargetReport),
            sizeof(RgnSteeringPoseReport),
            sizeof(RgnSteeringTarget),
            sizeof(RgnSteeringTargetMotion),
            sizeof(RgnSteeringEpoch),
            sizeof(RgnSteeringLead),
            sizeof(RgnSteeringPredictionSettings),
            sizeof(double),
            sizeof(RgnVec3),
            sizeof(RgnSteeringFrame),
            sizeof(RgnSteeringLocalPose)};
}

CollectionTargetWireLayout collectionTargetWireLayout() noexcept {
    return {sizeof(RgnSteeringTrailInput),
            sizeof(RgnSteeringTrailSample),
            sizeof(RgnSteeringRegionInput),
            sizeof(RgnSteeringTargetReport),
            sizeof(RgnSteeringDestinationInput),
            sizeof(RgnSteeringRandomPointReport),
            sizeof(RgnSteeringWanderInput),
            sizeof(RgnSteeringWanderReport),
            sizeof(RgnVec3)};
}

StandaloneWireLayout standaloneWireLayout() noexcept {
    return {sizeof(RgnSteeringInput),
            sizeof(RgnSteeringEpoch),
            sizeof(double),
            sizeof(RgnSteeringPredictionSettings),
            sizeof(RgnSteeringRangeSettings),
            sizeof(RgnSteeringFacingSettings),
            sizeof(RgnSteeringReport),
            sizeof(RgnSteeringTerm),
            sizeof(RgnSteeringTargetMotion),
            sizeof(RgnSteeringSpringSettings),
            {sizeof(RgnSteeringComposition),
             sizeof(RgnSteeringExtendedComposition),
             sizeof(RgnSteeringExtendedReport),
             sizeof(RgnSteeringSelectionReport),
             sizeof(RgnSteeringSpringRequest),
             sizeof(RgnVec3),
             sizeof(RgnSteeringTarget),
             sizeof(RgnSteeringFacing),
             sizeof(RgnSteeringFacingObservation),
             sizeof(RgnSteeringDisplacement),
             sizeof(RgnSteeringPlaneCorrection),
             sizeof(RgnSteeringDrive),
             sizeof(RgnSteeringNormalVelocity),
             sizeof(RgnSteeringRadiusProgram),
             sizeof(RgnSteeringEllipse),
             sizeof(RgnSteeringFrame),
             sizeof(RgnSteeringLead),
             sizeof(RgnSteeringAngularVelocity)},
            {sizeof(RgnSteeringSelection),
             sizeof(RgnSteeringGuardSelection),
             sizeof(RgnSteeringCondition),
             sizeof(RgnSteeringGuardNode)}};
}
}

namespace rgn_java::smoothing {
constinit const RegistryWireLayout registryWireLayout{sizeof(RgnSmoothingRegistryInput),
                                                      sizeof(RgnSmoothingRegistryReport),
                                                      sizeof(RgnSmoothingRegistry*),
                                                      sizeof(RgnSteeringKey),
                                                      sizeof(RgnNavigationSmoothingInfo)};
}
