#pragma once
#include <rgn/motion/control/cbs/pair_matching/work_eligibility_contract.h>

#include <concepts>
#include <cstddef>
#include <optional>
namespace rgn::coordination_detail {
struct CbsMatchingPairCertificate {
    std::optional<double> lowerBound;
    bool normalized{};
};
struct CbsPairMatchingResult {
    std::optional<double> lowerBound;
    bool normalized{};
};
// Certificates use the same finite absolute arrival objective as node.cost.
// Absent lowerBound certifies infeasibility; a normalized result means the
// unadmitted node's route masks/objective changed, so the consumer must restart
// matching. Physical queries, route normalization and their charges belong to
// this borrowed synchronous oracle; none may be retained by a matching policy.
template <class Oracle>
concept CbsMatchingPairOracle =
    requires(const Oracle& oracle, std::size_t first, std::size_t second, double current) {
        { oracle(first, second, current) } -> std::same_as<CbsMatchingPairCertificate>;
    };
// A policy aggregates admissible nonnegative pair improvements on disjoint
// agents only. It borrows the query context and unadmitted node; it may allocate
// local scratch solely through context.memory and must destroy it before return
// or exception. expand admits work/cancellation before each candidate pair;
// no callback/node/PMR resource or geometry is retained or independently queried.
// Consumers freeze keys only after normalization and matching have completed.
// Pair objectives are rounded canonical two-term sums. Raw pair differences do
// not certify an n-term canonical objective; exact aggregation requires the
// same-snapshot complete lattice proof. The default conservatively encloses
// the whole objective, refusing unsupported numeric modes before PMR/oracles.
// Costs are nonnegative monotone unary minima; callbacks preserve numeric mode.
template <class Policy, class Context, class Node, class Oracle>
concept CbsPairMatchingPolicy =
    CbsMatchingPairOracle<Oracle>
    && requires(const Policy& policy, Context& context, Node& node, const Oracle& oracle) {
           { policy(context, node, oracle) } -> std::same_as<CbsPairMatchingResult>;
       };
// Optional work-selection port. Policies supporting it preserve the shared
// traversal's admission order and borrow the eligibility only for this call.
// Legacy/injected three-argument policies remain substitutable; the domain
// declines snapshot reuse for them rather than changing their implementation.
template <class Policy, class Context, class Node, class Oracle, class Eligibility>
concept CbsPairMatchingEligibilityPolicy = CbsPairMatchingPolicy<Policy, Context, Node, Oracle>
                                           && CbsPairWorkEligibility<Eligibility, Context, Node>
                                           && requires(const Policy& policy,
                                                       Context& context,
                                                       Node& node,
                                                       const Oracle& oracle,
                                                       const Eligibility& eligible) {
                                                  {
                                                      policy(context, node, oracle, eligible)
                                                  } -> std::same_as<CbsPairMatchingResult>;
                                              };
} // namespace rgn::coordination_detail
