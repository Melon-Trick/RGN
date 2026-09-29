#pragma once

#include <beyond_the_stars/motion/control/reservation_candidate_view.h>
#include <beyond_the_stars/motion/control/reservation_recovery_validation.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory_resource>
#include <optional>
#include <span>
#include <vector>

namespace beyond_the_stars::motion_detail {
template <class Expand>
[[nodiscard]] inline std::optional<NavigationReservationRecovery>
invalidReservationCandidates(const NavigationReservations& table,
                             ReservationCandidateView agents,
                             const NavigationReservationRecoverySettings& settings,
                             NavigationReservationInfo stamp,
                             std::pmr::memory_resource* memory,
                             const Expand& expand) {
    if (auto invalid = invalidRecoveryGroup(agents.size(), settings))
        return invalid;
    NavigationReservationRecovery result;
    std::size_t points{};
    std::pmr::vector<std::uint64_t> identities(memory);
    identities.reserve(agents.size());
    for (std::size_t a = 0; a < agents.size(); ++a) {
        result.failedAgent = a;
        const auto candidates = agents.routes(a);
        if (candidates.empty())
            return result;
        const auto* destination = agents.destination(a);
        if (destination
            && (!destination->position.finite() || !std::isfinite(destination->tolerance)
                || destination->tolerance < 0))
            return result;
        identities.push_back(candidates.front().execution.identity);
        for (const auto& candidate : candidates) {
            expand();
            if (!sameReservationAgent(candidates.front(), candidate, !destination)
                || (destination
                    && distance(candidate.schedule.terminal.position, destination->position)
                           > destination->tolerance))
                return result;
            if (auto invalid = invalidPreparedReservations(
                    table, std::span(&candidate, 1), settings, stamp, memory)) {
                invalid->failedAgent = a;
                return invalid;
            }
            if (candidate.schedule.points.size() > settings.maximumPoints - points) {
                result.status = PathStatus::budgetExceeded;
                result.conflict.status = ReservationStatus::budgetExceeded;
                return result;
            }
            points += candidate.schedule.points.size();
        }
    }
    std::ranges::sort(identities);
    if (std::adjacent_find(identities.begin(), identities.end()) != identities.end())
        return result;
    return std::nullopt;
}
} // namespace beyond_the_stars::motion_detail
