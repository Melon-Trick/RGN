#pragma once

#include <rgn/motion/control/reservation_candidate_view.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/query_failure.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory_resource>
#include <vector>

namespace rgn::coordination_detail {
// Own only the sorted replacement identities in the supplied PMR resource;
// the resource must outlive this value. MaximumRoutes also certifies the unchanged validated
// catalog cardinality. Counts describe the unchanged retained table snapshot, not route feasibility
// or a publication reservation.
struct CbsRetainedCapacity {
    explicit CbsRetainedCapacity(std::pmr::memory_resource* memory) : owners(memory) {}
    ~CbsRetainedCapacity() = default;
    CbsRetainedCapacity(CbsRetainedCapacity&&) noexcept = default;
    CbsRetainedCapacity& operator=(CbsRetainedCapacity&&) = delete;
    CbsRetainedCapacity(const CbsRetainedCapacity&) = delete;
    CbsRetainedCapacity& operator=(const CbsRetainedCapacity&) = delete;
    [[nodiscard]] bool owns(std::uint64_t identity) const {
        return std::ranges::binary_search(owners, identity);
    }
    std::pmr::vector<std::uint64_t> owners;
    std::size_t thirdPartyAgents{}, thirdPartyPoints{}, maximumPoints{}, maximumRoutes{};
};

// Borrow validated nonempty catalogs and a retained identity/points range under
// the caller's read lock, with a non-reclaiming PMR resource. The table's
// bounded point-count invariant makes the
// retained sum representable. Preserve owner-vector growth before capacity
// checks; never reserve early, charge work, reclaim via host callbacks or copy
// trajectories. Refusal propagates and releases the owned identity scratch.
template <class Reservations>
[[nodiscard]] CbsRetainedCapacity
captureCbsRetainedCapacity(motion_detail::ReservationCandidateView agents,
                           const Reservations& reservations,
                           const NavigationReservationSettings& settings,
                           std::size_t maximumPoints,
                           std::pmr::memory_resource* memory) {
    CbsRetainedCapacity result(memory);
    for (std::size_t a = 0; a < agents.size(); ++a) {
        const auto routes = agents.routes(a);
        result.owners.push_back(routes.front().execution.identity);
        result.maximumRoutes = std::max(result.maximumRoutes, routes.size());
    }
    std::ranges::sort(result.owners);
    for (const auto& [identity, reservation] : reservations)
        if (!result.owns(identity)) {
            ++result.thirdPartyAgents;
            result.thirdPartyPoints += reservation.points.size();
        }
    if (result.thirdPartyAgents > settings.maximumAgents
        || result.thirdPartyPoints > settings.maximumPoints
        || agents.size() > settings.maximumAgents - result.thirdPartyAgents)
        throw query_detail::QueryFailure(PathStatus::budgetExceeded);
    result.maximumPoints =
        std::min(maximumPoints, settings.maximumPoints - result.thirdPartyPoints);
    return result;
}
} // namespace rgn::coordination_detail
