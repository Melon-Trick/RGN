#pragma once
#include <concepts>
#include <optional>
#include <span>
namespace rgn::coordination_detail {
// Borrowed synchronous complete clique input. Unary costs are nonnegative;
// every pairLower is a certified absolute two-agent cost in lexicographic
// (i,j), i<j order, for the same node/routes/ticks/objective snapshot.
// The complete objective must have its exact integer-lattice proof BEFORE
// selection. Empty/off-grid/nonfinite/unsupported/overflow inputs return absent,
// not infeasible. Output is an admissible gain above the unary total, not an
// absolute floor. No allocation, host/work admission, geometry or retained views.
struct CbsIntegralCliqueInputs {
    std::span<const double> unary;
    std::span<const double> pairLower;
};
template <class Calculate>
concept CbsIntegralCliqueGain =
    requires(const Calculate& calculate, CbsIntegralCliqueInputs inputs) {
        { calculate(inputs) } noexcept -> std::same_as<std::optional<double>>;
    };
} // namespace rgn::coordination_detail
