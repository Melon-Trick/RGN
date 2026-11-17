// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/movement_route.h>
#include "detail/route_costs.h"
#include <cmath>

namespace rgn {
namespace {
using Status = SearchSourceStatus;
bool valid(const MovementRoutePreference& preference) noexcept {
    switch (preference.mode) {
        case MovementRouteMode::fastest:
            return preference.preferredClearance == 0 && preference.clearanceWeight == 0;
        case MovementRouteMode::clearance:
            return std::isfinite(preference.preferredClearance) && preference.preferredClearance > 0
                   && preference.clearanceWeight == 0;
        case MovementRouteMode::balanced:
            return std::isfinite(preference.preferredClearance) && preference.preferredClearance > 0
                   && std::isfinite(preference.clearanceWeight) && preference.clearanceWeight > 0;
    }
    return false;
}
MovementRouteCost builtinCost(const MovementRoutePreference& preference,
                              const MovementCandidate& candidate,
                              const MovementModel& model,
                              MovementWorld& world,
                              WorkContext& context) {
    const auto duration = candidate.request().duration;
    if (preference.mode == MovementRouteMode::fastest)
        return {Status::ready, movement_detail::fastestRouteCost(duration)};

    auto* provider = dynamic_cast<MovementRouteClearanceProvider*>(&world);
    if (!provider)
        return {Status::unsupported};
    const auto measured = provider->clearance(candidate, model, context);
    if (measured.status != Status::ready)
        return {measured.status};
    if (!std::isfinite(measured.distance) || measured.distance < 0)
        return {Status::invalid};
    const auto cost = preference.mode == MovementRouteMode::clearance
                          ? movement_detail::clearanceRouteCost(
                                duration, measured.distance, preference.preferredClearance)
                          : movement_detail::balancedRouteCost(duration,
                                                               measured.distance,
                                                               preference.preferredClearance,
                                                               preference.clearanceWeight);
    return {Status::ready, cost};
}
} // namespace

bool validMovementRouteSelection(const MovementRouteSelection& selection) noexcept {
    if (const auto* preference = std::get_if<MovementRoutePreference>(&selection))
        return valid(*preference);
    const auto* objective = std::get_if<std::shared_ptr<const MovementRouteObjective>>(&selection);
    return objective && *objective && objective->use_count() > 0;
}

bool supportsMovementRoute(const MovementRouteSelection& selection,
                           const MovementWorld& world) noexcept {
    const auto* preference = std::get_if<MovementRoutePreference>(&selection);
    return !preference || preference->mode == MovementRouteMode::fastest
           || dynamic_cast<const MovementRouteClearanceProvider*>(&world);
}

MovementRouteCost movementRouteCost(const MovementRouteSelection& selection,
                                    const MovementCandidate& candidate,
                                    const MovementModel& model,
                                    MovementWorld& world,
                                    WorkContext& context) {
    if (!validMovementRouteSelection(selection))
        return {Status::invalid};
    const auto current = [&] {
        return candidate.sourceRevision() == world.revision()
               && candidate.modelRevision() == model.revision();
    };
    if (!current())
        return {Status::stale};
    if (!context.work.consume(1))
        return {Status::workLimit};
    const auto* preference = std::get_if<MovementRoutePreference>(&selection);
    const auto score =
        preference ? builtinCost(*preference, candidate, model, world, context)
                   : std::get<std::shared_ptr<const MovementRouteObjective>>(selection)->score(
                         candidate, model, world, context);
    if (context.work.exhausted())
        return {Status::workLimit};
    if (!current())
        return {Status::stale};
    if (static_cast<unsigned>(score.status) > static_cast<unsigned>(Status::numericRange))
        return {Status::invalid};
    if (score.status != Status::ready)
        return {score.status};
    if (!std::isfinite(score.value))
        return {Status::numericRange};
    return score.value >= 0 ? score : MovementRouteCost{Status::invalid};
}
} // namespace rgn
