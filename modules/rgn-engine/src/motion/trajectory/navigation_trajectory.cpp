#include <rgn/motion/trajectory/fitting/attempt.h>
#include <rgn/motion/trajectory/fitting/pipeline.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/motion/trajectory/navigation_trajectory_state.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_path.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/volume/volume.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "rgn/framework/memory/shared_budget_allocator.h"
#include "rgn/motion/trajectory/smoothing_settings.h"

namespace rgn {
namespace {

using namespace trajectory_detail;
using namespace trajectory_detail::fitting;

} // namespace

bool NavigationTrajectorySettings::valid() const noexcept {
    return std::isfinite(agentRadius) && agentRadius >= 0.0F && std::isfinite(tangentScale)
           && tangentScale >= 0.0F && tangentScale <= 2.0F && std::isfinite(maximumChordLength)
           && maximumChordLength > 0.0F && std::isfinite(maximumCurveDeviation)
           && maximumCurveDeviation > 0.0F && maximumSamples >= 2 && maximumRepairIterations > 0;
}

bool NavigationTrajectorySample::valid() const noexcept {
    return position.finite() && tangent.finite() && facing.finite()
           && tangent.lengthSquared() > 0.5F && facing.lengthSquared() > 0.5F
           && std::isfinite(distance) && distance >= 0.0F && std::isfinite(normalizedDistance)
           && normalizedDistance >= 0.0F && normalizedDistance <= 1.0F && std::isfinite(curvature)
           && curvature >= 0.0F;
}

NavigationTrajectory::NavigationTrajectory() = default;
std::size_t NavigationTrajectory::ownedStorageBytes() const noexcept {
    return implementation_ ? sizeof(Implementation) + pathOwnedStorageBytes(implementation_->source)
                                 + implementation_->segments.capacity() * sizeof(CurveSegment)
                                 + implementation_->samples.capacity() * sizeof(ArcSample)
                           : 0;
}
NavigationTrajectory::~NavigationTrajectory() = default;
NavigationTrajectory::NavigationTrajectory(NavigationTrajectory&&) noexcept = default;
NavigationTrajectory& NavigationTrajectory::operator=(NavigationTrajectory&&) noexcept = default;
NavigationTrajectory::NavigationTrajectory(std::unique_ptr<Implementation> implementation)
    : implementation_(std::move(implementation)) {}

NavigationTrajectoryBuildResult NavigationTrajectory::build(const Path& path,
                                                            const Volume& volume,
                                                            NavigationTrajectorySettings settings,
                                                            SmoothingSettings smoothing) {
    return build(path, VolumeTrajectoryConstraint(volume), settings, std::move(smoothing));
}

NavigationTrajectoryBuildResult NavigationTrajectory::build(const Path& path,
                                                            const TrajectoryConstraint& constraint,
                                                            NavigationTrajectorySettings settings,
                                                            SmoothingSettings smoothing) {
    return build(path, constraint, settings, std::move(smoothing), {});
}
NavigationTrajectoryBuildResult
NavigationTrajectory::build(const Path& path,
                            const TrajectoryConstraint& constraint,
                            NavigationTrajectorySettings settings,
                            SmoothingSettings smoothing,
                            const std::shared_ptr<RetainedMemoryBudget>& memoryBudget) {
    bool geometricRefusalsOnly = true;
    return buildCandidate(path,
                          constraint,
                          settings,
                          std::move(smoothing),
                          memoryBudget,
                          true,
                          geometricRefusalsOnly);
}

NavigationTrajectoryBuildResult
NavigationTrajectory::buildCandidate(const Path& path,
                                     const TrajectoryConstraint& constraint,
                                     NavigationTrajectorySettings settings,
                                     SmoothingSettings smoothing,
                                     const std::shared_ptr<RetainedMemoryBudget>& memoryBudget,
                                     bool refineUncertified,
                                     bool& geometricRefusalsOnly) {
    // Keep the owned strategy alive through the original parameter lifetime,
    // after the budget pin is released. This move adds no reference or callback.
    const auto ownedSmoothing = std::move(smoothing);
    // Pin before contains/stamp/strategy callbacks can release or reseat their
    // caller's handle. Every recursive fitter and allocation keeps this same
    // user-selected ledger. O(1) added handle/storage; allocation, callbacks,
    // reference-count contention and final destruction retain separate costs.
    // NOLINTNEXTLINE(performance-unnecessary-copy-initialization): required ownership pin.
    const auto budget = memoryBudget;
    if (auto refusal = validateSource(path, constraint, settings, ownedSmoothing))
        return std::move(*refusal);

    Implementation::FittingAttempt attempt{path,
                                           constraint,
                                           settings,
                                           ownedSmoothing,
                                           budget,
                                           refineUncertified,
                                           geometricRefusalsOnly,
                                           constraint.stamp()};
    if (attempt.prepareBaseline())
        return attempt.publish(std::move(attempt.baseline));
    return attempt.fit();
}

bool NavigationTrajectory::valid() const noexcept {
    return implementation_ && !implementation_->segments.empty()
           && implementation_->samples.size() >= 2 && implementation_->length > 0.0F;
}

bool NavigationTrajectory::validFor(const Volume& volume) const noexcept {
    return validFor(VolumeTrajectoryConstraint(volume));
}

bool NavigationTrajectory::validFor(const TrajectoryConstraint& constraint) const {
    return valid() && implementation_->stamp == constraint.stamp();
}

float NavigationTrajectory::clearanceRadius() const noexcept {
    return implementation_ ? implementation_->settings.agentRadius : 0.0F;
}

float NavigationTrajectory::length() const noexcept {
    return valid() ? implementation_->length : 0.0F;
}

std::size_t NavigationTrajectory::segmentCount() const noexcept {
    return valid() ? implementation_->segments.size() : 0;
}

std::size_t NavigationTrajectory::sampleCount() const noexcept {
    return valid() ? implementation_->samples.size() : 0;
}

std::uint64_t NavigationTrajectory::volumeRevision() const noexcept {
    return valid() ? implementation_->stamp.revision : 0;
}

const Path& NavigationTrajectory::sourcePath() const noexcept {
    static const Path empty;
    return valid() ? implementation_->source : empty;
}

NavigationTrajectoryBuildStatus NavigationTrajectory::retarget(const Volume& volume,
                                                               Vec3 destination) {
    return retarget(VolumeTrajectoryConstraint(volume), destination);
}

NavigationTrajectoryBuildStatus
NavigationTrajectory::retarget(const TrajectoryConstraint& constraint, Vec3 destination) {
    if (!valid() || !destination.finite())
        return NavigationTrajectoryBuildStatus::invalidPath;
    auto lease = implementation_->memoryBudget ? implementation_->memoryBudget->tryReserve(
                                                     pathOwnedStorageBytes(implementation_->source))
                                               : std::optional<RetainedMemoryBudget::Reservation>{};
    if (implementation_->memoryBudget && !lease)
        return NavigationTrajectoryBuildStatus::sampleBudgetExceeded;
    Path candidate = implementation_->source;
    candidate.points.back().position = destination;
    auto rebuilt = build(candidate,
                         constraint,
                         implementation_->settings,
                         implementation_->smoothing,
                         implementation_->memoryBudget);
    if (!rebuilt)
        return rebuilt.status;
    *this = std::move(*rebuilt.trajectory);
    return NavigationTrajectoryBuildStatus::success;
}

} // namespace rgn
