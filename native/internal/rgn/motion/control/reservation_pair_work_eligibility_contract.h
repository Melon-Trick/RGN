#pragma once
#include <concepts>
#include <cstddef>
namespace rgn::coordination_detail {
// Synchronous borrowed work selection, invoked after expand and unused-member
// admission, before unary costs or certificates. False skips an optional lower
// bound contribution; it never certifies clearance, feasibility or noPath.
// True still requires the paid pair oracle. Implementations must not mutate the
// node, retain context/callbacks, allocate scratch, or bypass cancellation/work
// admission. Domain contact checks may charge through the borrowed context;
// metadata selectors only select work and yield no cost or certificate.
template <class Eligibility, class Context, class Node>
concept CbsPairWorkEligibility = requires(const Eligibility& eligible,
                                          Context& context,
                                          const Node& node,
                                          std::size_t first,
                                          std::size_t second) {
    { eligible(context, node, first, second) } -> std::same_as<bool>;
};
} // namespace rgn::coordination_detail
