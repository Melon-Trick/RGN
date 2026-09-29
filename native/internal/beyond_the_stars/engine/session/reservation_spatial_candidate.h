#pragma once

#include <beyond_the_stars/navigation/foundation/memory/shared_budget_allocator.h>
#include <beyond_the_stars/planning/core/navigation_query_policy.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <cstdint>
#include <memory>
#include <utility>

namespace beyond_the_stars::engine_detail {
/// One candidate-generation policy, independent of CBS admission. It composes the retained
/// host policy and rejects a captured spatial patch during native fine routing. The resulting
/// route still goes through the ordinary profile-aware planner and physical forecast.
class ReservationSpatialExclusion final : public NavigationQueryPolicy {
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

private:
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
} // namespace beyond_the_stars::engine_detail
