#pragma once
#include <rgn/framework/math/exact_dyadic_sum.h>

#include <concepts>
namespace rgn::coordination_detail {
// Optional capability: complete lattice proof of the same immutable objective
// snapshot, not a sample or two-term certificate. Unsupported policy exposes no
// port and retains its original bound. No state/resource or callback retained.
template <class Matching>
concept CbsMatchingObjectiveProofProvider = requires(const Matching& matching) {
    {
        matching.completeObjectiveProof()
    } noexcept -> std::same_as<framework_detail::ExactDyadicSumCertificate>;
};
} // namespace rgn::coordination_detail
