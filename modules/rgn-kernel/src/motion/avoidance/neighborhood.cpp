// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/motion/neighborhood.h>
#include <rgn/motion/neighbor_validation.h>
#include "builtins.h"
#include <cmath>

namespace rgn {
namespace {
bool validRevision(SourceRevision value) noexcept {
    return value.identity && value.revision;
}
}
bool validNeighborDescription(const NeighborDescription& value) noexcept {
    return validRevision(value.revision) && validRevision(value.frame)
           && std::isfinite(value.sampledAt) && std::isfinite(value.validUntil)
           && value.sampledAt <= value.validUntil;
}
bool validNeighborObservation(const NeighborObservation& value, double sampledAt) noexcept {
    const auto& observed = value.observation;
    return observed.body.value && validRevision(observed.source) && observed.version
           && observed.time == sampledAt && observed.state.position.finite()
           && observed.state.velocity.finite()
           && (!observed.owner || validRevision(*observed.owner))
           && (value.knowledge == NeighborKnowledge::positionOnly
               || value.knowledge == NeighborKnowledge::linearVelocity)
           && (!value.reciprocalPolicy
               || (validRevision(*value.reciprocalPolicy)
                   && value.knowledge == NeighborKnowledge::linearVelocity));
}
NeighborStatus neighborQueryStatus(const NeighborDescription& source,
                                   const NeighborQuery& query) noexcept {
    if (!validRevision(query.population) || !validRevision(query.frame)
        || !std::isfinite(query.time) || (query.excluded && !query.excluded->value))
        return NeighborStatus::invalidInput;
    if (query.population != source.revision)
        return NeighborStatus::stale;
    if (query.frame != source.frame)
        return NeighborStatus::incompatibleFrame;
    if (query.time < source.sampledAt || query.time > source.validUntil)
        return NeighborStatus::stale;
    if (!source.coverage
        || source.coverage->classify(query.envelope.minimum()) != PointRelation::inside
        || source.coverage->classify(query.envelope.maximum()) != PointRelation::inside)
        return NeighborStatus::missingCoverage;
    return NeighborStatus::ready;
}
NeighborPopulationBuilder&
NeighborPopulationBuilder::observations(std::span<const NeighborObservation> value) noexcept {
    observations_ = value;
    return *this;
}
NeighborBuild NeighborPopulationBuilder::build(const NeighborDescription& description,
                                               NeighborLimits limits,
                                               WorkBudget& work,
                                               std::pmr::memory_resource& upstream) const noexcept {
    return neighbor_detail::buildBvhNeighbors(observations_, description, limits, work, upstream);
}
} // namespace rgn
