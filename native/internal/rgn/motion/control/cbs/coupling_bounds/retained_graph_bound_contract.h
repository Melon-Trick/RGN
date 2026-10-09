#pragma once
#include <rgn/motion/control/cbs/coupling_bounds/cached_history_source_contract.h>
#include <rgn/motion/control/cbs/pair_matching/matching_contract.h>

#include <optional>
namespace rgn::coordination_detail {
// Optional global coupling floor on this unadmitted immutable snapshot. Metadata
// only filters still-paid complete pair observations; unknown contributes0.
// Empty outer optional declines unsupported numerics/capability, never noPath.
// Inner absent lowerBound requires paid complete infeasibility. No normalization
// or new solve, physical geometry, retained callback, or owner mutation. Local
// scratch only through context.memory, destroyed on return/exception; every
// probe/assignment step retains work/cancellation. Objective proof mandatory.
template <class Retained>
concept CbsRetainedGraphPairObservation =
    requires(const Retained& retained, std::size_t a, std::size_t b, double current) {
        { retained(a, b, current) } -> std::same_as<std::optional<CbsMatchingPairCertificate>>;
    };
template <class Policy, class Context, class Node, class Source, class Query, class Retained>
concept CbsRetainedGraphBound =
    CbsPairCachedHistorySource<Source> && CbsPairHistoryIdentityQuery<Query>
    && CbsRetainedGraphPairObservation<Retained>
    && requires(const Policy& policy,
                Context& context,
                const Node& node,
                const Source& source,
                const Query& query,
                const Retained& retained) {
           {
               policy(context, node, source, query, retained)
           } -> std::same_as<std::optional<CbsPairMatchingResult>>;
       };
} // namespace rgn::coordination_detail
