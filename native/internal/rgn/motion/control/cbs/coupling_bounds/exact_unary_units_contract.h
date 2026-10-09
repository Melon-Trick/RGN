#pragma once
#include <concepts>
#include <cstdint>
#include <memory_resource>
#include <optional>
#include <vector>
namespace rgn::coordination_detail {
// Convert one objective read per actor from this immutable node into units of
// the supplied exact objective proof. Caller admits the count/options shape.
// No pair observations or cache semantics; preserve cost exceptions and work.
// Owned scratch uses context.memory and releases on refusal/exception/return.
// Empty optional declines off-lattice values, never certifies infeasibility.
template <class Policy, class Context, class Node>
concept CbsExactUnaryUnits = requires(const Policy& policy, Context& context, const Node& node) {
    { policy(context, node) } -> std::same_as<std::optional<std::pmr::vector<std::uint64_t>>>;
};
} // namespace rgn::coordination_detail
