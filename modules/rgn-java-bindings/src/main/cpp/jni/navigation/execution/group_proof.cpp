// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "group_proof.h"

namespace rgn_java::jni::navigation::execution::group {
rgn::AvoidancePopulation buildPopulation(JNIEnv& env,
                                         jobject actors,
                                         jobject separation,
                                         std::size_t actorCount,
                                         const rgn::NeighborDescription& description,
                                         rgn::SourceRevision world,
                                         const rgn::NeighborLimits& limits,
                                         rgn::WorkContext& context) {
    Sequence sequence(env);
    std::pmr::vector<rgn::NeighborObservation> observations(&context.memory);
    observations.reserve(actorCount);
    // A+G record decodes and O(1) local refs per row; List.get/VM costs
    // are separate. Input, index and proof share one PMR cap/work grant.
    // No owner/index is retained or published by the raw proof.
    for (std::size_t index = 0; index < actorCount; ++index) {
        LocalFrame locals(env, 48);
        if (!locals.valid())
            throw JavaException{};
        const auto value = sequence.at(actors, static_cast<jint>(index));
        typed(env, value, "rgn/motion/avoidance/AvoidanceSnapshot$Actor");
        Record actor(env, value);
        const auto observation = movement::readObservation(
            env, actor.object("observation", "Lrgn/movement/Observation;"));
        if (observation.source != world)
            throw Refusal{"STALE"};
        const auto envelope =
            geometry::bounds(env, actor.object("envelope", "Lrgn/geometry/Bounds;"));
        if (!envelope)
            throw Refusal{"INVALID"};
        observations.push_back({observation,
                                *envelope,
                                actor.flag("hasVelocity") ? rgn::NeighborKnowledge::linearVelocity
                                                          : rgn::NeighborKnowledge::positionOnly,
                                {}});
    }
    const auto neighbors = rgn::NeighborPopulationBuilder()
                               .observations(observations)
                               .build(description, limits, context.work, context.memory);
    if (!neighbors.source)
        throw avoidance::Refusal{neighbors.status};
    Record settings(env, separation);
    // Canonical nonzero axis/zero coefficients satisfy population setup;
    // this operation uses continuous separation, never the ORCA solver.
    const auto prepared = rgn::AvoidancePopulation::prepare(neighbors.source,
                                                            {settings.number("horizon"),
                                                             settings.number("maximumActorSpeed"),
                                                             settings.number("maximumActorRadius"),
                                                             settings.number("clearance"),
                                                             {1, 0, 0},
                                                             0,
                                                             0,
                                                             0},
                                                            context.work);
    if (!prepared.population)
        throw avoidance::Refusal{prepared.status};
    // The index owns its copy. Release O(A) decode storage before the sweep
    // while keeping the same peak counter, upstream quota and work grant.
    return *prepared.population;
}
}
