// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/formation_snapshot.h"
#include <rgn/support/interval_arithmetic.h>

namespace rgn {
namespace {
NeighborStatus placementStatus(SteeringStatus status) noexcept {
    switch (status) {
        case SteeringStatus::staleTarget:
            return NeighborStatus::stale;
        case SteeringStatus::incompatibleFrame:
            return NeighborStatus::incompatibleFrame;
        case SteeringStatus::workLimit:
            return NeighborStatus::workLimit;
        case SteeringStatus::numericRange:
            return NeighborStatus::numericRange;
        default:
            return NeighborStatus::invalidInput;
    }
}

std::optional<Aabb>
placementBounds(const NeighborObservation& actor, Vec3 target, double clearance) noexcept {
    using namespace interval_detail;
    const auto bounds = [clearance](double low, double high, double before, double after) {
        const auto offset =
            before == after ? Interval{0, 0} : translated({-before, -before}, after);
        return add(add({low, high}, offset), {-clearance, clearance});
    };
    const auto lo = actor.envelope.minimum(), hi = actor.envelope.maximum();
    const auto p = actor.observation.state.position;
    const auto x = bounds(lo.x, hi.x, p.x, target.x);
    const auto y = bounds(lo.y, hi.y, p.y, target.y);
    const auto z = bounds(lo.z, hi.z, p.z, target.z);
    return x.valid() && y.valid() && z.valid()
               ? Aabb::fromCorners({x.lo, y.lo, z.lo}, {x.hi, y.hi, z.hi})
               : std::nullopt;
}
} // namespace

FormationPlacementResult selectFreeFormationSlot(const NeighborSource& source,
                                                 const SteeringFrameObservation& frame,
                                                 const FormationPlacementRequest& request,
                                                 WorkBudget& work) noexcept {
    const auto& assignments = request.assignments;
    const auto& expected = request.epoch;
    const auto& observed = request.observed;
    if (!work.consume(1))
        return {NeighborStatus::workLimit, {}};
    const auto snapshot = steering_detail::validateFormationSnapshot(
        source.description(), assignments.formation, assignments.population, expected);
    if (snapshot != SteeringStatus::ready)
        return {placementStatus(snapshot), {}};
    const auto frameStatus = steering_detail::validateGuideEpoch(
        frame.epoch, frame.revision, expected.steering, expected.formation);
    if (frameStatus != SteeringStatus::ready)
        return {placementStatus(frameStatus), {}};
    const auto actors = source.observations();
    if (!observed.body.value || request.bodyIndex >= actors.size()
        || assignments.slots.size() != actors.size() || !std::isfinite(request.clearance)
        || request.clearance < 0)
        return {NeighborStatus::invalidInput, {}};
    const auto& actor = actors[request.bodyIndex];
    if (!steering_detail::sameSteeringObservation(actor.observation, observed)
        || observed.time != expected.steering.time)
        return {NeighborStatus::stale, {}};

    // S ordered candidate identities, A actors: O(S*A + S) charged local
    // work, plus at most S spatial count queries, with O(1) local and
    // retained memory. No allocation or copy of the population or table.
    // Keeping the borrowed, actor-ordered assignments avoids a second index.
    std::uint64_t last{};
    for (const auto& slot : request.candidates) {
        if (!work.consume(1))
            return {NeighborStatus::workLimit, {}};
        if (slot.identity <= last || !slot.offset.finite())
            return {NeighborStatus::invalidInput, {}};
        last = slot.identity;
    }
    for (const auto& slot : request.candidates) {
        bool assigned = false;
        for (std::size_t index = 0; index < assignments.slots.size(); ++index) {
            if (!work.consume(1))
                return {NeighborStatus::workLimit, {}};
            if (index != request.bodyIndex && assignments.slots[index].identity == slot.identity) {
                assigned = true;
                break;
            }
        }
        if (assigned)
            continue;
        const auto target =
            resolveFormationSlot(frame, slot, assignments.formation, expected, work);
        if (!target.target)
            return {placementStatus(target.status), {}};
        const auto bounds = placementBounds(actor, target.target->position, request.clearance);
        if (!bounds)
            return {NeighborStatus::numericRange, {}};
        const auto query = source.query({assignments.population,
                                         expected.steering.frame,
                                         expected.steering.time,
                                         *bounds,
                                         observed.body},
                                        {},
                                        work);
        if (work.exhausted())
            return {NeighborStatus::workLimit, {}};
        if (query.status == NeighborStatus::outputLimit && query.count == 0 && query.requiredCount)
            continue;
        if (query.status != NeighborStatus::ready)
            return {query.status, {}};
        if (query.count || query.requiredCount)
            return {NeighborStatus::invalidInput, {}};
        return {NeighborStatus::ready,
                FormationPlacement{slot.identity,
                                   *target.target,
                                   expected,
                                   assignments.population,
                                   observed.source,
                                   observed.body,
                                   observed.version}};
    }
    return {NeighborStatus::ready, {}};
}
} // namespace rgn
