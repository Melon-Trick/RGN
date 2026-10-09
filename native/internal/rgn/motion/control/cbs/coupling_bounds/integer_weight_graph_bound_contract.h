#pragma once
#include <rgn/motion/control/cbs/pair_matching/matching_contract.h>

#include <concepts>
#include <cstdint>
#include <optional>
#include <span>
namespace rgn::coordination_detail {
// Borrow a row-major symmetric, nonnegative, zero-diagonal matrix on an
// immutable objective snapshot. The caller certifies its integer edge demands
// with the same exact objective proof as the unary base; no cache provenance is
// implied. Unknown edges are zero. Count <=64 and all weights <2^53.
// No pair solve, normalization, history publication or owner mutation. Scratch
// uses context.memory; assignment steps retain context.expand admission.
// Empty optional declines unsupported shape/numerics/assignment, never noPath.
// A zero matrix preserves the supplied base verbatim, including signed zero.
template <class Policy, class Context>
concept CbsIntegerWeightGraphBound = requires(
    const Policy& policy, Context& context, double base, std::span<const std::uint64_t> weights) {
    { policy(context, base, weights) } -> std::same_as<std::optional<CbsPairMatchingResult>>;
};
} // namespace rgn::coordination_detail
