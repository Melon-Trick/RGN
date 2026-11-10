// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "navigation.h"
#include <rgn/motion/steering.h>

namespace rgn_java::steering_wire {
RgnSteeringEpoch wireEpoch(const rgn::SteeringEpoch&) noexcept;
rgn::SteeringEpoch epoch(const RgnSteeringEpoch&) noexcept;
RgnRevision wireRevision(rgn::SourceRevision) noexcept;
RgnSteeringOwnedTarget wireTarget(const rgn::SteeringTargetObservation&) noexcept;
// Keys in output reports must point to static native storage.
RgnSteeringKey wireBuiltinKey(std::string_view) noexcept;
RgnSteeringPlaneCorrection wirePlaneCorrection(const rgn::SteeringPlaneRequest&) noexcept;
std::optional<RgnSteeringDrive> wireVelocityDrive(const rgn::SteeringDriveRequest&) noexcept;
std::optional<rgn::Vec3> optionalVector(const RgnVec3*) noexcept;
bool validMotion(const RgnSteeringTargetMotion*) noexcept;
rgn::SteeringTarget target(const RgnSteeringTarget&,
                           std::optional<rgn::SteeringTargetMotion>&) noexcept;
rgn::SteeringPredictionSettings predictionSettings(const RgnSteeringPredictionSettings&) noexcept;
rgn::SteeringLeadPrediction leadPrediction(const RgnSteeringLead&) noexcept;
rgn::SteeringFrameObservation frameObservation(const RgnSteeringFrame&) noexcept;
RgnStatus reportStatus(rgn::SteeringStatus, RgnSteeringIssue&) noexcept;
rgn::SteeringStatus readGuardNodes(std::span<const RgnSteeringGuardNode>,
                                   std::pmr::vector<rgn::SteeringGuardNode>&,
                                   rgn::WorkBudget&);
struct CompositionStorage {
    std::optional<rgn::SteeringTargetMotion> targetMotion, facingMotion;
    std::optional<rgn::SteeringFacingObservation> observed, attitude;
    std::optional<rgn::SteeringDisplacementPrediction> prediction;
    std::optional<rgn::SteeringAngularVelocityTarget> angularVelocity;
    std::optional<rgn::SteeringFrameObservation> orbitFrame;
};
rgn::SteeringSettings settings(const RgnSteeringInput&,
                               const RgnSteeringExtendedComposition* = nullptr,
                               const RgnSteeringSpringSettings* = nullptr) noexcept;
bool matchingResponseSettings(const RgnSteeringExtendedComposition&,
                              const rgn::SteeringSettings&) noexcept;
inline bool validSpringIntent(const RgnSteeringSpringRequest& request) noexcept {
    return unsigned(bool(request.composition)) + bool(request.selection) + bool(request.guards)
           == 1;
}
const rgn::SteeringRegistry& builtInSteeringRegistry();
const std::shared_ptr<const rgn::SteeringRegistry>& sharedBuiltInSteeringRegistry();
rgn::SteeringStatus decodeComposition(const RgnSteeringInput&,
                                      const RgnSteeringComposition*,
                                      const RgnSteeringExtendedComposition*,
                                      rgn::WorkBudget&,
                                      CompositionStorage&,
                                      rgn::SteeringComposition&) noexcept;
struct Selection {
    const RgnSteeringSelection* simple{};
    const RgnSteeringGuardSelection* guards{};
    explicit operator bool() const noexcept {
        return simple || guards;
    }
    const RgnSteeringExtendedComposition* choices() const noexcept {
        return guards ? guards->choices : simple->choices;
    }
};
rgn::SteeringBranchSelection
selectComposition(const RgnSteeringInput&, Selection, rgn::WorkBudget&, std::pmr::memory_resource&);
RgnStatus writePreference(const rgn::SteeringEvaluation&,
                          RgnSteeringReport&,
                          RgnSteeringExtendedReport* = nullptr) noexcept;
} // namespace rgn_java::steering_wire
