#pragma once

#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/planning/core/navigation_domain_route.h>
#include <rgn/planning/core/route_preferences.h>

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>

namespace rgn {

class RetainedMemoryBudget;
namespace motion_detail {
struct MotionPlanSupportAccess;
}

/// Policy for one continuous provider segment. Dimensions are supplied separately from the agent.
struct MotionPlanSettings {
    NavigationTrajectorySettings fitting;
    std::size_t maximumSteeringRefinements{
        configuration::defaults::trajectory::ground::maximumSteeringRefinements};
    float maximumSurfaceDeviation{
        configuration::defaults::trajectory::ground::maximumSurfaceDeviation};
    /// Bounds selected input triangles; multi-snapshot preprocessing also caps pair checks at 3x.
    std::size_t maximumCorridorTriangles{
        configuration::defaults::trajectory::ground::maximumCorridorTriangles};
    SmoothingSettings smoothing;
    RoutePreferences routing;
    [[nodiscard]] bool valid() const noexcept;
};

/// Certification or failure diagnostic. Retaining a source route does not make it executable:
/// known invalid corridors and incompatible bodies must be rejected by the controller.
enum class MotionPlanStatus {
    invalid,
    certifiedGround,
    missingCorridor,
    requiresActionSplit,
    incompatibleBody,
    invalidCorridor,
    fittingFailed,
    /// Ordered provider spans and explicit actions; inspect each segment for its certificate.
    composite,
    /// Certified against the provider's retained swept-segment oracle (see constraintStamp).
    certifiedProvider,
    /// Prepared storage could not be admitted; contains no executable path or segment.
    budgetExceeded,
    /// Explicit linear mode uses the retained discrete route and per-step support checks.
    discrete,
};

/// Immutable execution plan shared by Engine, controller and UI.
/// An explicit status distinguishes certified curves from unchanged discrete fallbacks; a failed
/// fit retains its source for diagnosis, but only geometrically permitted steering may execute.
/// An off-mesh jump is never labelled as a walkable curve. Domain transitions
/// remain owned by the service's action executor. Copies share both curve and corridor storage.
/// Construction performs no new path search and is bounded by fitting and corridor budgets.
class MotionPlan final {
public:
    MotionPlan() = default;
    using ConstraintResolver =
        std::function<std::shared_ptr<const TrajectoryConstraint>(NavProviderId, const Path&)>;
    /// Fits an action-free span against a retained provider snapshot. Unlike Ground, clearance
    /// is not baked: physical agentRadius plus fitting.agentRadius bounds the swept body.
    [[nodiscard]] static MotionPlan
    buildConstrained(Path path,
                     std::shared_ptr<const TrajectoryConstraint> constraint,
                     float agentRadius,
                     const MotionPlanSettings& settings = {});
    /// Explicit whole-construction admission, distinct from buildRoute's retained-only ledger.
    /// Counts the adopted source/plan owner, the fitter's copied source/curve and bounded scratch,
    /// including simultaneously live candidates. Copies and exported aliases retain their charges;
    /// this ledger must therefore also admit prepared plans still alive after construction.
    /// The caller-allocated input exists before entry. Shared corridor/constraint implementations,
    /// control blocks, allocator metadata and the small refusal diagnostic are excluded.
    /// Owner admission may reclaim through the supplied ledger. Its identity is pinned before
    /// callbacks; refusal returns budgetExceeded with no path/segments. Other allocation failures
    /// may throw. Passing null preserves the ordinary unbudgeted construction contract,
    /// including host admission exceptions. Taking the handle by value pins its identity.
    [[nodiscard]] static MotionPlan
    buildConstrained(Path path,
                     std::shared_ptr<const TrajectoryConstraint> constraint,
                     float agentRadius,
                     const MotionPlanSettings& settings,
                     std::shared_ptr<RetainedMemoryBudget> constructionBudget);
    /// Ordered selected surfaces may share a waypoint or expose one adjacent-point connector.
    /// Each connector must pass the selected surface union's swept-chord certificate, including
    /// extra clearance, before either curved or linear execution. Missing intermediate coverage,
    /// disconnected surfaces, incompatible bodies and exhausted union quotas remain refusals.
    [[nodiscard]] static MotionPlan buildGround(Path path,
                                                float agentRadius,
                                                float agentHeight,
                                                const MotionPlanSettings& settings = {});
    /// Prepares every provider span before publication. No fitting is deferred to update().
    /// A composite is not a globally certified curve: actions remain explicit and each leaf has
    /// its own status. Cancellation/deadlines are checked between bounded segment fits.
    /// Consecutive views within one provider are coalesced only after their surface union is
    /// certified. Storage seams then do not reset look-ahead or arrival braking. Physical actions
    /// and provider boundaries stay explicit; failed union fits retain the original local leaves
    /// only at a shared waypoint. An exposed connector never falls back to independent leaves.
    /// Optional admission counts each shared plan/leaf owner, its private path arrays, curves,
    /// samples and action guides once. Corridor snapshots share one lease with admitted routes
    /// and caches, independent of their lifetime. Excludes retained constraint
    /// implementations and construction scratch. Failure returns budgetExceeded with no segments.
    [[nodiscard]] static MotionPlan
    buildRoute(const MultiDomainPathResult& route,
               float agentRadius,
               float agentHeight,
               const MotionPlanSettings& settings = {},
               const QueryControl& control = {},
               const ConstraintResolver& resolveConstraint = {},
               const std::shared_ptr<RetainedMemoryBudget>& retainedBudget = {});
    [[nodiscard]] std::size_t segmentCount() const noexcept;
    /// Captures a provider-local leaf, independently owning its shared immutable payload.
    [[nodiscard]] std::optional<MotionPlan> segment(std::size_t index) const noexcept;
    /// Inclusive indices refer to path(), never to the local leaf's path.
    [[nodiscard]] std::optional<DomainSegment> segmentRange(std::size_t index) const noexcept;
    /// Transition after segment index. The final segment has no departure.
    [[nodiscard]] const TransitionTraversal* departure(std::size_t index) const noexcept;
    [[nodiscard]] MotionPlanStatus status() const noexcept;
    [[nodiscard]] const Path& path() const noexcept;
    /// Immutable source alias retaining this plan's storage and admission. No buffers are copied.
    /// Empty plans return null. Copies survive destruction of this facade; do not mutate aliases.
    [[nodiscard]] std::shared_ptr<const Path> sharedPath() const noexcept;
    [[nodiscard]] const NavigationTrajectory* trajectory() const noexcept;
    /// Retained support evidence, also available after a failed fit or for a one-point landing.
    /// Its presence certifies neither a curve nor the physical action that reaches this support.
    [[nodiscard]] const TrajectoryConstraint* constraint() const noexcept;
    /// Required extra clearance of the constraint: baked Ground inset or full Volume radius.
    [[nodiscard]] float clearanceRadius() const noexcept;
    /// Empty if fitting was never attempted (for example an incompatible body or missing corridor).
    [[nodiscard]] std::optional<NavigationTrajectoryBuildStatus> fittingStatus() const noexcept;
    /// Constraint actually submitted to fitting, retained even when fitting fails.
    /// Identifies a snapshot/policy, not necessarily a live-world revision.
    [[nodiscard]] std::optional<TrajectoryConstraintStamp> constraintStamp() const noexcept;

private:
    friend struct motion_detail::MotionPlanSupportAccess;
    struct Implementation;
    std::shared_ptr<const Implementation> implementation_;
};

} // namespace rgn
