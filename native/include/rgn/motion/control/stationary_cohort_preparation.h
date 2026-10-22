#pragma once

#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/navigation_stationary_ground.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>

namespace rgn {
/// Borrowed synchronous request. configuration supplies profile/tracking/fitting
/// settings ONLY; its path and progress are not reused. terrain is the explicit
/// retained world oracle, not an implicitly unwrapped old controller support.
/// expectedSource identifies the caller's frozen world snapshot. identity and
/// revision identify the host intention; the host revalidates them before use.
/// All objects/arrays remain alive until prepareStationaryGroundCohort returns;
/// the native owner freezes their values before the first oracle callback.
/// clearanceRadius is the oracle's nonnegative EXTRA clearance (zero is valid
/// for baked Ground). The caller supplies a terrain snapshot compatible with the
/// profile; the independent reservation body still encloses that profile.
struct StationaryGroundCohortMember {
    std::uint64_t identity, revision;
    const MovementController& configuration;
    std::shared_ptr<const TrajectoryConstraint> terrain;
    TrajectoryConstraintStamp expectedSource;
    MovementState initial;
    Vec3 centerOffset, target;
    float bodyRadius, clearanceRadius, arrivalPrecision;
    NavigationIncrementalSettings routing;
    StationaryVisibilityPolicy visibility{static_cast<StationaryVisibilityPolicy>(
        configuration::defaults::pathfinding::stationaryGround::visibilityPolicy)};
    std::size_t maximumPairChecks;
    std::span<const MovementPredictionMode> modes;
    const QueryControl& execution;
};
/// REQUIRED explicit cohort ceilings, distinct from individual guidance permission.
/// Zero ceilings are invalid/ungranted, never implicit defaults. maximumBodies
/// includes members and fixed observations. Omitted margin and forecast fields use their owning
/// schema defaults; braking and a global centerOffset are unsupported here (each
/// member supplies its own physical center). All trials share these allowances.
struct StationaryCohortGrant {
    // Structural permission sentinels, not behavioral defaults: even plain
    // default-initialization must leave every required ceiling ungranted.
    std::size_t maximumBodies{}, maximumOrders{}, maximumCertificateChecks{};
    float trackingMargin{configuration::defaults::runtime::reservationRecovery::trackingMargin};
    NavigationMotionScheduleSettings forecast;
};
/// First closed initial-occupation conflict in the frozen input snapshot. Each
/// index belongs to requests when its fixed flag is false, or fixed observations
/// when true; these are NOT indices into a published/retained candidate array.
/// The witness is independent of subsequent source changes and owns no source.
/// It proves incompatibility with the requested spherical tubes at capture, not
/// physical penetration or general MAPF infeasibility. No conflict is retained
/// for invalid/interrupted/incomplete scans or later routing/forecast refusals.
struct StationaryCohortInitialConflict {
    std::size_t firstIndex{}, secondIndex{};
    bool firstFixed{}, secondFixed{};
    bool operator==(const StationaryCohortInitialConflict&) const = default;
};
/// Work includes rejected orders and initial occupancy certification. certificates
/// counts full-order certificates only; certificateChecks includes the initial check. Byte usage
/// is an observed shared-ledger checkpoint, not a transient peak or process RSS.
struct StationaryCohortPreparationInfo {
    MovementPreparationStatus status{MovementPreparationStatus::invalidRequest};
    std::size_t members{}, orders{}, candidates{}, certificates{};
    std::size_t physicalSteps{}, certificateChecks{}, observedAdmittedBytes{};
    double beginSeconds{}, endSeconds{};
    bool exhaustedOrderSpace{};
    /// Present only when the initial complete pair predicate witnessed noPath.
    /// Available on refusal even though members is zero and no owner is retained.
    std::optional<StationaryCohortInitialConflict> initialConflict;
};
/// Immutable host receipt in input order. Revisions are caller identities, not
/// permission to publish; sourceStatus also cannot validate unknown host state.
struct StationaryCohortMemberReceipt {
    std::uint64_t identity{}, revision{};
    MovementState initial;
    Vec3 centerOffset;
    float bodyRadius{};
    TrajectoryConstraintStamp source;
    std::size_t pairChecks{}, expandedNodes{};
};
/// Owned private preparation, not reservation publication or movement authority.
/// Copies share frozen inputs, forecasts and their ledger; serialize source
/// mutations and sourceStatus calls. An extracted candidate owns its own profile,
/// controls, support and forecast independently of this facade's lifetime.
class PreparedStationaryGroundCohort {
public:
    PreparedStationaryGroundCohort() = default;
    [[nodiscard]] explicit operator bool() const noexcept;
    [[nodiscard]] const StationaryCohortPreparationInfo& info() const noexcept;
    [[nodiscard]] std::optional<StationaryCohortGrant> grant() const noexcept;
    [[nodiscard]] std::optional<StationaryCohortMemberReceipt> member(std::size_t) const noexcept;
    [[nodiscard]] std::optional<std::size_t> order(std::size_t) const noexcept;
    [[nodiscard]] PreparedMovementController candidate(std::size_t) const noexcept;
    /// Full logical occupation, including initial wait and common-horizon hold;
    /// O(1) reads, no copy/allocation. Refused/out-of-range reads return 0/absent.
    [[nodiscard]] std::size_t pointCount(std::size_t index) const noexcept;
    [[nodiscard]] std::optional<NavigationTimedPoint> point(std::size_t member,
                                                            std::size_t point) const noexcept;
    /// Checks captured world generations and controls only. The caller MUST also
    /// validate current identities/revisions, physical observations and permission
    /// before one atomic publication and complete reserved execution, including waits.
    [[nodiscard]] MovementPreparationStatus sourceStatus() const;

private:
    struct Implementation;
    std::shared_ptr<Implementation> implementation_;
    StationaryCohortPreparationInfo info_;
    friend PreparedStationaryGroundCohort
    prepareStationaryGroundCohort(std::span<const StationaryGroundCohortMember>,
                                  std::span<const NavigationStationaryGroundBody>,
                                  const StationaryCohortGrant&,
                                  const QueryControl&);
};
/// Freeze and admit ALL requests/identifiers/modes/control signals/fixed bodies
/// before any world callback. execution MUST supply a nonnull shared ledger;
/// distinct member/routing ledgers and observers are refused. Members start at
/// exact rest. Only fixed-world Ground, enclosing spheres and supported action-free
/// controller modes are accepted. Unknown moving bodies are never treated as fixed.
/// Initial waits and terminal occupations use the explicit tracking margin; no
/// margin reduction, clock clipping, implicit order grant or budget reset occurs.
/// Success retains a complete cohort; refusal retains diagnostics but no candidates.
/// Foreign exceptions propagate with no result/publication; the attempted grant
/// cannot be implicitly retried. Source callbacks and preexisting shared geometry
/// retain their own admission contracts. This finite ordering/visibility search
/// is incomplete and supplies no general MAPF completeness or host-physics guarantee.
[[nodiscard]] PreparedStationaryGroundCohort
prepareStationaryGroundCohort(std::span<const StationaryGroundCohortMember>,
                              std::span<const NavigationStationaryGroundBody>,
                              const StationaryCohortGrant&,
                              const QueryControl&);
} // namespace rgn
