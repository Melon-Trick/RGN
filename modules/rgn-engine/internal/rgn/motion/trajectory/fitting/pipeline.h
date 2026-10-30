#pragma once
#include <rgn/motion/trajectory/navigation_trajectory_state.h>
#include <rgn/motion/trajectory/smoothing_settings.h>
#include <rgn/motion/trajectory/uncertified_curve_candidate.h>
#include <rgn/planning/core/navigation_path.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>
#include <vector>
namespace rgn::trajectory_detail::fitting {
// Synchronous borrowed fitting stages. The caller pins the ledger before ANY
// oracle, validates inputs, keeps all buffers stable and owns their admissions.
// Callbacks may refuse/throw: no stage publishes, retries an operation, refunds
// work, retains an input or transfers movement authority. Exceptions propagate.
// Source validation reports the first existing refusal in callback order.
std::optional<NavigationTrajectoryBuildResult> validateSource(const Path&,
                                                              const TrajectoryConstraint&,
                                                              const NavigationTrajectorySettings&,
                                                              const SmoothingSettings&);
double quality(const NavigationTrajectory&,
               std::span<const ArcSample>,
               const TrajectoryConstraint&,
               const NavigationTrajectorySettings&,
               const SmoothingSettings&);
std::array<bool, 2> addBoundaryRuns(std::vector<Vec3>&,
                                    const TrajectoryConstraint&,
                                    const NavigationTrajectorySettings&);
void refreshBoundaryRuns(std::vector<Vec3>&, const std::array<bool, 2>&);
bool repairBoundaryKnots(const Path&,
                         std::vector<Vec3>&,
                         const std::vector<std::uint8_t>&,
                         std::vector<std::uint8_t>&,
                         const TrajectoryConstraint&,
                         float,
                         float);
// One private pass: paired points/tangents/factors have equal extents >=2.
// Output already contains its first sample and has cleared segments/length.
// Failed segments mark the same invalid knots; a sample-cap refusal stops at the
// same segment. Output may be partial on refusal and is never published here.
struct CurvePassInput {
    std::span<const Vec3> points;
    std::span<const std::pair<Vec3, Vec3>> tangents;
    const std::array<bool, 2>& boundaryRuns;
    const CurveCertificationCandidates& candidates;
    const NavigationTrajectorySettings& settings;
    const SmoothingSettings& smoothing;
    const TrajectoryConstraint& constraint;
    foundation_detail::SharedBudgetVector<std::pair<float, Vec3>>& flattened;
    bool& geometricRefusalsOnly;
};
struct CurvePassOutput {
    foundation_detail::SharedBudgetVector<CurveSegment>& segments;
    foundation_detail::SharedBudgetVector<ArcSample>& samples;
    float& length;
    std::vector<std::uint8_t>& invalid;
    NavigationTrajectoryBuildStatus& failure;
};
bool appendCertifiedCurve(const CurvePassInput&, const CurvePassOutput&);
enum class CandidateStage {
    repair,
    certify,
    exhausted,
    invalidated
};
struct CandidateSelection {
    CandidateStage stage;
    const char* message{};
};
struct CandidateSelectionInput {
    const NavigationTrajectorySettings& settings;
    const TrajectoryConstraint& constraint;
    const TrajectoryConstraintStamp& stamp;
    std::size_t repair;
    bool refineUncertified;
    bool baseline;
    bool geometricRefusalsOnly;
};
// Ordered fact about the next existing stage, not permission to renew/retry a
// public command. Selection only exchanges the admitted private buffers.
CandidateSelection selectNextCandidate(const CandidateSelectionInput&,
                                       CurveCertificationCandidates&);
} // namespace rgn::trajectory_detail::fitting
