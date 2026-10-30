#pragma once
#include <rgn/motion/control/cbs/pair_matching/exact_dyadic_disjoint.h>
#include <rgn/motion/control/cbs/pair_matching/first_positive_disjoint.h>
#include <rgn/motion/control/cbs/pair_matching/integral_clique_disjoint.h>
#include <rgn/motion/control/cbs/domains/time_admission_contract.h>
namespace rgn::coordination_detail {
using CbsDefaultPairMatching = CbsFirstPositiveDisjointPairMatching;
template <class Action>
decltype(auto) withCbsPairMatching(const CbsRelativeTimeCertificate& admission,
                                   const Action& action) {
    if (admission.exactObjective)
        return action(CbsIntegralCliqueDisjointMatching(*admission.exactObjective));
    return action(CbsDefaultPairMatching{});
}
} // namespace rgn::coordination_detail
