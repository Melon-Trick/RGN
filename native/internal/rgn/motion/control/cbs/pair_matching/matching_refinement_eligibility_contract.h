#pragma once
#include <rgn/motion/control/cbs/coupling_bounds/cached_history_source_contract.h>
namespace rgn::coordination_detail {
// Pure readonly metadata work opportunity on the borrowed current snapshot.
// False declines optional refinement. True yields no cost, contact, certificate
// or infeasibility; all mathematical uses remain separately paid. No allocation,
// admission, state mutation, retained callback, or physical oracle.
template <class Policy, class Source, class Hint, class Query>
concept CbsMatchingRefinementEligibility = CbsPairCachedHistorySource<Source>
                                           && requires(const Policy& policy,
                                                       const Source& source,
                                                       const Hint& hints,
                                                       const Query& query,
                                                       std::size_t count) {
                                                  {
                                                      policy(source, hints, query, count)
                                                  } noexcept -> std::same_as<bool>;
                                              };
} // namespace rgn::coordination_detail
