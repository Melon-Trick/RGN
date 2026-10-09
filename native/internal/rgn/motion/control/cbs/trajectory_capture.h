#pragma once

#include <rgn/motion/control/cbs/indexed_occupant.h>
#include <rgn/motion/control/cbs/retained_capacity.h>
#include <rgn/motion/control/reservation/candidate_view.h>
#include <rgn/planning/coordination/reservation_trajectory_index.h>

#include <cstddef>
#include <memory_resource>
#include <vector>

namespace rgn::coordination_detail {
// Own index containers and spatial bounds in one non-reclaiming PMR resource.
// Points remain borrowed from the validated catalogs/retained snapshot under
// the caller's read lock. Both input storage and resource must outlive capture.
// Moving the value preserves those borrows; copying/reassignment is forbidden.
struct CbsTrajectoryCapture {
    explicit CbsTrajectoryCapture(std::pmr::memory_resource* memory)
        : routes(memory), obstacles(memory) {}
    ~CbsTrajectoryCapture() = default;
    CbsTrajectoryCapture(CbsTrajectoryCapture&&) noexcept = default;
    CbsTrajectoryCapture& operator=(CbsTrajectoryCapture&&) = delete;
    CbsTrajectoryCapture(const CbsTrajectoryCapture&) = delete;
    CbsTrajectoryCapture& operator=(const CbsTrajectoryCapture&) = delete;
    std::pmr::vector<std::pmr::vector<ReservationTrajectoryIndex>> routes;
    std::pmr::vector<CbsIndexedOccupant> obstacles;
};

// Compose the existing charged spatial-index builder without copying points or
// changing allocation/work order: route containers and indices first, retained
// occupants second. Identities follow input agent/route order then retained
// iteration order, excluding replacements. Cancellation and allocation failure
// propagate, releasing all partially built bounds/containers. No cache, search,
// metrics, callback retention or publication belongs to this capture.
template <class Reservations, class Expand>
[[nodiscard]] CbsTrajectoryCapture
captureCbsTrajectories(motion_detail::ReservationCandidateView agents,
                       const Reservations& reservations,
                       const CbsRetainedCapacity& retained,
                       std::pmr::memory_resource* memory,
                       const Expand& expand) {
    CbsTrajectoryCapture result(memory);
    std::size_t indexIdentity{};
    result.routes.reserve(agents.size());
    for (std::size_t agent = 0; agent < agents.size(); ++agent) {
        const auto routes = agents.routes(agent);
        auto& indices = result.routes.emplace_back();
        indices.reserve(routes.size());
        for (const auto& route : routes)
            indices.emplace_back(route.schedule.points, memory, expand, indexIdentity++);
    }
    result.obstacles.reserve(retained.thirdPartyAgents);
    for (const auto& [identity, reservation] : reservations)
        if (!retained.owns(identity))
            result.obstacles.push_back(
                {identity,
                 reservation.radius,
                 ReservationTrajectoryIndex(reservation.points, memory, expand, indexIdentity++)});
    return result;
}
} // namespace rgn::coordination_detail
