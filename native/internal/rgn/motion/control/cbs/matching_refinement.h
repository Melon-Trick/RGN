#pragma once
#include <rgn/motion/control/pair_matching/monotone_retained_refinement.h>
#include <rgn/motion/control/pair_matching/retained_identity_opportunity.h>
namespace rgn::coordination_detail {
// Central built-in composition of the optional synchronous refinement family.
// The relative domain owns injected policies under the shared contracts; no
// consumer dispatch, geometry choice or public mode identity belongs here.
using CbsDefaultMatchingRefinement = CbsMonotoneRetainedRefinement;
using CbsDefaultMatchingRefinementEligibility = CbsRetainedIdentityOpportunity;
} // namespace rgn::coordination_detail
