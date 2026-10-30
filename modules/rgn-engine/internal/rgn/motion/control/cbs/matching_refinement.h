#pragma once
#include <rgn/framework/assignment/free_column_assignment.h>
#include <rgn/motion/control/cbs/pair_matching/monotone_retained_refinement.h>
#include <rgn/motion/control/cbs/pair_matching/triangle_free_cycle_opportunity.h>
namespace rgn::coordination_detail {
// Central built-in composition of the optional synchronous refinement family.
// The relative domain owns injected policies under the shared contracts; no
// consumer dispatch, geometry choice or public mode identity belongs here.
using CbsDefaultMatchingRefinement =
    CbsMonotoneRetainedRefinement<framework_detail::FreeColumnAssignment>;
using CbsDefaultMatchingRefinementEligibility = CbsTriangleFreeCycleOpportunity;
} // namespace rgn::coordination_detail
