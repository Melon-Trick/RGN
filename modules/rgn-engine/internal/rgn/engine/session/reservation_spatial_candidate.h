#pragma once

#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/planning/core/navigation_query_policy.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/core/query_waypoint_proposals.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>

namespace rgn::engine_detail {
/// One candidate-generation policy, independent of CBS admission. It composes the retained
/// host policy and rejects a captured spatial patch during native fine routing. The resulting
/// route still goes through the ordinary profile-aware planner and physical forecast.
class ReservationSpatialExclusion final : public NavigationQueryPolicy,
                                          public query_detail::QueryWaypointProposals {
public:
    ReservationSpatialExclusion(std::shared_ptr<const NavigationQueryPolicy> retained,
                                TrajectoryConstraintStamp stamp,
                                Aabb patch,
                                std::uint64_t referenceFrame,
                                std::uint64_t frameRevision,
                                std::uint64_t cellReference)
        : retained_(std::move(retained)), stamp_(stamp), patch_(patch),
          referenceFrame_(referenceFrame), frameRevision_(frameRevision),
          cellReference_(cellReference) {}

    [[nodiscard]] QueryPolicyOperations operations() const noexcept override {
        return queryPolicyOperation(QueryPolicyOperation::filter)
               | (retained_ ? retained_->operations() : 0);
    }

    [[nodiscard]] float evaluate(const QueryPolicyContext& context) const override {
        const bool forwarded =
            retained_ && (retained_->operations() & queryPolicyOperation(context.operation));
        const float original = forwarded ? retained_->evaluate(context) : context.defaultValue;
        if (context.operation != QueryPolicyOperation::filter || original != 1.F)
            return original;
        if (context.domain == stamp_.domain && context.source == stamp_.source
            && context.revision == stamp_.revision && context.referenceFrame == referenceFrame_
            && context.frameRevision == frameRevision_
            && ((cellReference_
                 && (context.fromReference == cellReference_
                     || context.toReference == cellReference_))
                || intersectSegmentAabb(context.from, context.to, patch_).hit))
            return 0;
        return original;
    }

    [[nodiscard]] std::size_t size() const noexcept override {
        // Four rectangle sides, in both directions: structural finite coverage.
        return cornerCount * directionCount;
    }
    [[nodiscard]] std::optional<query_detail::QueryWaypointProposal>
    proposal(const QueryPolicyContext& context, std::size_t index) const noexcept override;

private:
    static constexpr std::size_t cornerCount = 4, directionCount = 2;
    std::shared_ptr<const NavigationQueryPolicy> retained_;
    TrajectoryConstraintStamp stamp_;
    Aabb patch_;
    std::uint64_t referenceFrame_{}, frameRevision_{}, cellReference_{};
};

[[nodiscard]] inline QueryOptions reservationSpatialCandidate(QueryOptions source,
                                                              TrajectoryConstraintStamp stamp,
                                                              Aabb patch,
                                                              std::uint64_t referenceFrame,
                                                              std::uint64_t frameRevision,
                                                              std::uint64_t cellReference) {
    source.customPolicy(std::allocate_shared<ReservationSpatialExclusion>(
        foundation_detail::SharedBudgetAllocator<ReservationSpatialExclusion>(
            source.execution.memoryBudget.get()),
        source.policies.generic,
        stamp,
        patch,
        referenceFrame,
        frameRevision,
        cellReference));
    return source;
}
} // namespace rgn::engine_detail
