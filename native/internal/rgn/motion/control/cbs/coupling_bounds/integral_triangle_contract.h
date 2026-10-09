#pragma once
#include <array>
#include <concepts>
#include <optional>
namespace rgn::coordination_detail {
struct CbsIntegralTriangleInputs {
    std::array<double, 3> unary;
    std::array<double, 3> pairLower; // (0,1), (1,2), (0,2), same absolute pair objective
};
// Pure improvement on exactly three actors, NOT an infeasibility certificate.
// Complete same-snapshot lattice proof applies to all unary/descendant costs.
// Pair inequalities and individual minima prove disjoint-group integral gain.
// Unknown/off-grid/overflow is absent, never noPath. No callbacks, geometry,
// allocation, retained query or execution credits. Caller owns paid pair probes
// and disjoint membership, then uses exact canonical objective accumulation.
template <class Strategy>
concept CbsIntegralTriangleGain =
    requires(const Strategy& strategy, CbsIntegralTriangleInputs inputs) {
        { strategy(inputs) } -> std::same_as<std::optional<double>>;
    };
} // namespace rgn::coordination_detail
