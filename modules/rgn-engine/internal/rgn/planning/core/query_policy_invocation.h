#pragma once
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/navigation_query_policy.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/planning/core/query_options.h>

#include <cmath>
#include <cstddef>
#include <limits>
#include <utility>

namespace rgn::query_detail {
/// Per-query failure state; the policy itself can be concurrently shared by independent queries.
class QueryPolicyInvocation {
public:
    explicit QueryPolicyInvocation(const NavigationQueryPolicy* policy,
                                   const QueryControl* control = nullptr) noexcept
        : policy_(policy), operations_(policy ? policy->operations() : 0),
          failed_((operations_ & ~allQueryPolicyOperations) != 0), control_(control) {}
    [[nodiscard]] bool uses(QueryPolicyOperation op) const noexcept {
        return (operations_ & queryPolicyOperation(op)) != 0;
    }
    [[nodiscard]] bool failed() const noexcept {
        return failed_;
    }
    [[nodiscard]] bool rejectedPath() const noexcept {
        return rejectedPath_;
    }
    [[nodiscard]] float
    evaluate(QueryPolicyContext context, QueryPolicyOperation op, float value) noexcept {
        if (!uses(op))
            return value;
        if (failed_ || stopped())
            return std::numeric_limits<float>::infinity();
        context.operation = op;
        context.defaultValue = value;
        try {
            const float result = policy_->evaluate(context);
            if (std::isfinite(result) && result >= 0
                && (op != QueryPolicyOperation::filter || result == 0 || result == 1))
                return stopped() ? std::numeric_limits<float>::infinity() : result;
        } catch (...) {
            failed_ = true;
        }
        failed_ = true;
        return std::numeric_limits<float>::infinity();
    }
    [[nodiscard]] bool allows(QueryPolicyContext context) noexcept {
        return evaluate(context, QueryPolicyOperation::filter, 1) == 1;
    }
    [[nodiscard]] PathResult finish(PathResult result) const {
        const auto status = interruption_ != PathStatus::success ? interruption_
                            : control_                           ? interruptionStatus(*control_)
                                                                 : PathStatus::success;
        if (status != PathStatus::success)
            return {status, {}, "custom query policy interrupted"};
        return failed_ ? PathResult{PathStatus::invalidRequest, {}, "custom query policy failed"}
                       : std::move(result);
    }
    [[nodiscard]] PathResult validatePath(PathResult result, QueryPolicyContext context) {
        if (result && uses(QueryPolicyOperation::filter)) {
            for (std::size_t i = 0; i < result.path.points.size(); ++i) {
                context.from = result.path.points[i == 0 ? 0 : i - 1].position;
                context.to = result.path.points[i].position;
                if (!allows(context)) {
                    rejectedPath_ = true;
                    result = {PathStatus::noPath, {}, "custom policy rejected reconstructed path"};
                    break;
                }
            }
        }
        return finish(std::move(result));
    }

private:
    [[nodiscard]] bool stopped() noexcept {
        if (interruption_ == PathStatus::success && control_)
            interruption_ = interruptionStatus(*control_);
        return interruption_ != PathStatus::success;
    }
    const NavigationQueryPolicy* policy_;
    QueryPolicyOperations operations_;
    bool failed_;
    bool rejectedPath_{};
    const QueryControl* control_;
    PathStatus interruption_{PathStatus::success};
};
} // namespace rgn::query_detail
