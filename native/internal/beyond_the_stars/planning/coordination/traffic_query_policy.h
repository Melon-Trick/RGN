#pragma once
#include <beyond_the_stars/planning/core/navigation_query_policy.h>

#include <memory>

namespace beyond_the_stars::planning_detail {
/// Compose a retained traffic snapshot with a host policy without recapturing mutable traffic.
class TrafficQueryPolicy final : public NavigationQueryPolicy {
public:
    TrafficQueryPolicy(std::shared_ptr<const NavigationQueryPolicy> traffic,
                       std::shared_ptr<const NavigationQueryPolicy> base)
        : traffic_(std::move(traffic)), base_(std::move(base)) {}
    QueryPolicyOperations operations() const noexcept override {
        return traffic_->operations() | (base_ ? base_->operations() : 0U);
    }
    float evaluate(const QueryPolicyContext& context) const override {
        auto forwarded = context;
        if (base_ && (base_->operations() & queryPolicyOperation(context.operation)))
            forwarded.defaultValue = base_->evaluate(context);
        return traffic_->evaluate(forwarded);
    }

private:
    std::shared_ptr<const NavigationQueryPolicy> traffic_, base_;
};
} // namespace beyond_the_stars::planning_detail
