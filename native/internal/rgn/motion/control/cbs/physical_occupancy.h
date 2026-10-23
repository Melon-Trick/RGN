#pragma once

#include <rgn/motion/control/cbs/indexed_occupant.h>
#include <rgn/motion/control/cbs/search/contract.h>
#include <rgn/motion/control/reservation/candidate_view.h>
#include <rgn/planning/coordination/reservation_trajectory_index.h>

#include <span>

namespace rgn::coordination_detail {
// Stateless physical implementation of CbsOccupancyOracle. All views and
// callbacks are borrowed for this preview only; the caller owns their storage,
// cache, accounting and lock. No allocation or new charge is introduced here.
template <class Indexed, class Conflict, class Expand>
class CbsPhysicalOccupancy {
public:
    CbsPhysicalOccupancy(motion_detail::ReservationCandidateView agents,
                         std::span<const CbsIndexedOccupant> obstacles,
                         float trackingMargin,
                         const Indexed& indexed,
                         const Conflict& conflict,
                         const Expand& expand)
        : agents_(agents), obstacles_(obstacles), trackingMargin_(trackingMargin),
          indexed_(indexed), conflict_(conflict), expand_(expand) {}

    [[nodiscard]] CbsOccupancyCheck check(std::size_t agent,
                                          motion_detail::ReservationDepartureOption option,
                                          std::span<const CbsFixedOccupancy> restrictions) const {
        const auto candidate = agents_.routes(agent)[option.route];
        const auto selected = indexed_(agent, option);
        for (const auto& obstacle : obstacles_) {
            const auto hit =
                conflict_(selected,
                          ReservationTrajectoryIndex::View{&obstacle.trajectory},
                          framework_detail::LinearRadiusSum{
                              static_cast<double>(candidate.execution.radius + trackingMargin_),
                              static_cast<double>(obstacle.radius)},
                          expand_);
            if (hit)
                return {false,
                        NavigationReservationConflict{
                            ReservationStatus::conflict, obstacle.identity, *hit}};
        }
        for (const auto& fixed : restrictions) {
            if (fixed.agent == agent)
                continue;
            const auto route = agents_.routes(fixed.agent)[fixed.option.route];
            if (conflict_(selected,
                          indexed_(fixed.agent, fixed.option),
                          framework_detail::LinearRadiusSum{
                              static_cast<double>(candidate.execution.radius + trackingMargin_),
                              static_cast<double>(route.execution.radius + trackingMargin_)},
                          expand_))
                return {false, std::nullopt};
        }
        return {true, std::nullopt};
    }

private:
    motion_detail::ReservationCandidateView agents_;
    std::span<const CbsIndexedOccupant> obstacles_;
    float trackingMargin_;
    const Indexed& indexed_;
    const Conflict& conflict_;
    const Expand& expand_;
};
} // namespace rgn::coordination_detail
