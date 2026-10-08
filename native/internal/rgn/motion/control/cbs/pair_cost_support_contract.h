#pragma once
#include <rgn/framework/math/exact_dyadic_sum.h>
#include <rgn/motion/control/reservation_cbs_departure.h>
#include <rgn/motion/control/reservation_cbs_search_admission.h>
#include <rgn/motion/control/reservation_pair_estimate_contract.h>

#include <array>
#include <concepts>
#include <memory_resource>
#include <optional>
#include <utility>
#include <vector>
namespace rgn::coordination_detail {
using CbsPairCostOption = std::array<motion_detail::ReservationDepartureOption, 2>;
// Complete support at one objective value, NOT a claim that this value is the
// feasible minimum. Empty support certifies only absence at this cost. The
// caller supplies admitted masks/ticks and a whole-snapshot objective proof;
// a partial scalar/mask certificate is not such a proof.
// Unary admission, route capabilities and pair geometry use the borrowed
// native services. Parent inter-participant difference constraints and other
// participants are relaxed; this superset can prove incompatibility, never
// full-node feasibility. Options belong to the same immutable snapshot.
// Move-only query-local PMR ownership; no callback or borrowed node is retained.
// Absence means unsupported. Work/control/allocation exceptions escape before
// publication, leaving no complete or partial result in the caller.
struct CbsPairCostSupport {
    CbsRoutePairQuery query;
    double cost;
    std::pmr::vector<CbsPairCostOption> options;
    CbsPairCostSupport(CbsRoutePairQuery queryValue,
                       double costValue,
                       std::pmr::memory_resource* memory)
        : query(queryValue), cost(costValue), options(memory) {}
    CbsPairCostSupport(CbsPairCostSupport&&) = default;
    CbsPairCostSupport& operator=(CbsPairCostSupport&&) = default;
    CbsPairCostSupport(const CbsPairCostSupport&) = delete;
    CbsPairCostSupport& operator=(const CbsPairCostSupport&) = delete;
    ~CbsPairCostSupport() = default;
};
template <class Context>
concept CbsPairCostSupportServices =
    CbsRoutedDepartureOracle<decltype(std::declval<Context>().earliest)>
    && CbsArrivalObjective<decltype(std::declval<Context>().cost)>
    && CbsPairConflictOracle<decltype(std::declval<Context>().conflict)>
    && CbsWorkAdmission<decltype(std::declval<Context>().expand)> && requires(Context& context) {
           { context.memory } -> std::convertible_to<std::pmr::memory_resource*>;
           { context.count } -> std::convertible_to<std::size_t>;
       };
template <class Strategy, class Context>
concept CbsPairCostSupportStrategy =
    CbsPairCostSupportServices<Context>
    && requires(const Strategy& strategy,
                Context& context,
                CbsRoutePairQuery query,
                std::optional<framework_detail::ExactDyadicSumCertificate> proof) {
           {
               strategy(context, query, double{}, proof)
           } -> std::same_as<std::optional<CbsPairCostSupport>>;
       };
// Disjoint pairs only. True witnesses a clear union at the two costs in this
// relaxation; false proves no such union. Same borrowed snapshot and complete
// inputs required. Unsupported overlap returns absent, never incompatible.
template <class Strategy, class Context>
concept CbsPairSupportCompatibilityStrategy = CbsPairCostSupportServices<Context>
                                              && requires(const Strategy& strategy,
                                                          Context& context,
                                                          const CbsPairCostSupport& first,
                                                          const CbsPairCostSupport& second) {
                                                     {
                                                         strategy(context, first, second)
                                                     } -> std::same_as<std::optional<bool>>;
                                                 };
} // namespace rgn::coordination_detail
