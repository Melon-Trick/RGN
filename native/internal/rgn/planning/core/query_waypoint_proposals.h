#pragma once
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_query_policy.h>

#include <array>
#include <cstddef>
#include <optional>

namespace rgn::query_detail {
/// Optional native policy capability, separate from the public callback ABI.
/// A proposal is two ordered intermediate points, not permission to cross a
/// filtered region. Providers project/query/certify every leg with the original
/// policy, selected search and shared work/point/storage ceilings. No geometry,
/// callback or execution owner is retained by this borrowed value.
struct QueryWaypointProposal {
    std::array<Vec3, 2> via;
};
/// Immutable finite source, borrowed synchronously with its owning query policy.
/// Indices are [0,size); nullopt means inapplicable in this provider/frame/stamp.
/// Metadata generation neither searches nor allocates. All implementations must
/// declare their finite coverage; noPath is not global geometric impossibility.
class QueryWaypointProposals {
public:
    QueryWaypointProposals() = default;
    QueryWaypointProposals(const QueryWaypointProposals&) = default;
    QueryWaypointProposals& operator=(const QueryWaypointProposals&) = default;
    QueryWaypointProposals(QueryWaypointProposals&&) = default;
    QueryWaypointProposals& operator=(QueryWaypointProposals&&) = default;
    virtual ~QueryWaypointProposals() = default;
    [[nodiscard]] virtual std::size_t size() const noexcept = 0;
    [[nodiscard]] virtual std::optional<QueryWaypointProposal>
    proposal(const QueryPolicyContext&, std::size_t index) const noexcept = 0;
};
} // namespace rgn::query_detail
