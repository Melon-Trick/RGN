#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <cstdint>
#include <functional>
#include <utility>

namespace beyond_the_stars {
enum class QueryPolicyOperation : std::uint32_t {
    filter,
    traversalCost,
    heuristic
};
using QueryPolicyOperations = std::uint32_t;
inline constexpr QueryPolicyOperations allQueryPolicyOperations = 7;
[[nodiscard]] constexpr QueryPolicyOperations
queryPolicyOperation(QueryPolicyOperation value) noexcept {
    const auto index = static_cast<std::uint32_t>(value);
    return index < 3 ? 1U << index : 0U;
}

/// Borrowed for one callback. Positions use the querying provider's spatial frame; a moving-frame
/// adapter transforms them to its caller's frame. References are backend-local and may be zero
/// for endpoints, reconstructed segments or heuristic goals. Never dereference them as pointers.
struct QueryPolicyContext {
    NavDomain domain;
    std::uint64_t source{}, revision{}, referenceFrame{}, frameRevision{};
    Vec3 from{}, to{};
    std::uint64_t fromReference{}, toReference{};
    QueryPolicyOperation operation{};
    /// Existing backend cost/heuristic, or 1 for an allowed directed segment.
    float defaultValue{};
};

/// Immutable, thread-safe host policy shared by Ground, Surface and Volume. No storage or voxel
/// representation is exposed. Filter returns exactly 0/1; costs/heuristics must be finite and
/// nonnegative. Exceptions or malformed values fail the whole query, never publish a partial path.
/// Custom heuristics must be admissible for A* optimality; Dijkstra does not call them.
class NavigationQueryPolicy {
public:
    NavigationQueryPolicy() = default;
    NavigationQueryPolicy(const NavigationQueryPolicy&) = default;
    NavigationQueryPolicy& operator=(const NavigationQueryPolicy&) = default;
    NavigationQueryPolicy(NavigationQueryPolicy&&) noexcept = default;
    NavigationQueryPolicy& operator=(NavigationQueryPolicy&&) noexcept = default;
    virtual ~NavigationQueryPolicy() = default;
    [[nodiscard]] virtual QueryPolicyOperations operations() const noexcept = 0;
    [[nodiscard]] virtual float evaluate(const QueryPolicyContext& context) const = 0;
};

/// Configure callbacks before sharing as const. Missing callbacks retain the backend default.
class NavigationQueryCallbacks final : public NavigationQueryPolicy {
public:
    using Scalar = std::function<float(const QueryPolicyContext&)>;
    using Filter = std::function<bool(const QueryPolicyContext&)>;
    NavigationQueryCallbacks& filter(Filter value) {
        filter_ = std::move(value);
        return *this;
    }
    NavigationQueryCallbacks& traversalCost(Scalar value) {
        cost_ = std::move(value);
        return *this;
    }
    NavigationQueryCallbacks& heuristic(Scalar value) {
        heuristic_ = std::move(value);
        return *this;
    }
    [[nodiscard]] QueryPolicyOperations operations() const noexcept override {
        return (filter_ ? queryPolicyOperation(QueryPolicyOperation::filter) : 0U)
               | (cost_ ? queryPolicyOperation(QueryPolicyOperation::traversalCost) : 0U)
               | (heuristic_ ? queryPolicyOperation(QueryPolicyOperation::heuristic) : 0U);
    }
    [[nodiscard]] float evaluate(const QueryPolicyContext& context) const override {
        switch (context.operation) {
            case QueryPolicyOperation::filter:
                return filter_ ? (filter_(context) ? 1.F : 0.F) : context.defaultValue;
            case QueryPolicyOperation::traversalCost:
                return cost_ ? cost_(context) : context.defaultValue;
            case QueryPolicyOperation::heuristic:
                return heuristic_ ? heuristic_(context) : context.defaultValue;
        }
        return context.defaultValue;
    }

private:
    Filter filter_;
    Scalar cost_, heuristic_;
};
} // namespace beyond_the_stars
