// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../motion/smoothing/registry_wire.h"
#include "../motion/steering/fixed_wire.h"
#include "../navigation/field/table_wire.h"
#include "../transport/navigation.h"

// Each layout has a fixed number of fields. Computing it takes O(1) time and
// space and preserves C record padding in the compatibility byte counters.
namespace rgn_java::destination {
TableWireLayout tableWireLayout() noexcept {
    return {{sizeof(RgnRevision),
             sizeof(RgnRevisableGraph),
             sizeof(uint64_t) + sizeof(void*),
             sizeof(RgnSearchPresence),
             sizeof(RgnSearchBound),
             sizeof(uint32_t),
             sizeof(RgnSearchArc)},
            sizeof(RgnDestinationTableInput),
            sizeof(void*),
            sizeof(RgnDestinationTableReport),
            sizeof(RgnDestinationLookupReport)};
}
PhysicalWireLayout physicalWireLayout() noexcept {
    return {sizeof(RgnGroundInput) + sizeof(RgnGroundHost) + sizeof(RgnSessionRevisions)
                + sizeof(RgnDestinationFieldReport) + sizeof(void*),
            sizeof(RgnTriangle),
            sizeof(RgnMove),
            sizeof(RgnVolumeInput) + sizeof(RgnVolumeHost) + sizeof(RgnSessionRevisions)
                + sizeof(RgnDestinationFieldReport) + sizeof(void*),
            sizeof(RgnVolumeVariant),
            sizeof(RgnVolumeMove),
            sizeof(RgnDestinationStateReport),
            sizeof(RgnSteeringFieldObservation),
            sizeof(RgnSteeringSampleReport)};
}
}

namespace rgn_java::steering {
FieldWireLayout fieldWireLayout() noexcept {
    return {sizeof(RgnSteeringFieldObservation),
            sizeof(RgnSteeringSampleReport),
            sizeof(RgnSteeringVectorSample),
            sizeof(RgnSteeringSurfaceSample),
            sizeof(RgnSteeringSurfaceReference),
            sizeof(RgnSteeringTerrainSettings),
            sizeof(RgnSteeringClimbSupport),
            sizeof(RgnRevision)};
}

SideWireLayout sideWireLayout() noexcept {
    return {sizeof(RgnSteeringSideGuide),
            sizeof(RgnSteeringSideReport),
            sizeof(RgnSteeringPassingInput)};
}

SectionWireLayout sectionWireLayout() noexcept {
    return {sizeof(RgnSteeringLaneSection),
            sizeof(RgnSteeringCorridorSection),
            sizeof(RgnSteeringSectionQuery),
            sizeof(RgnSteeringSectionReport)};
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
