// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "separation_proof.h"
#include "../../support/list_cursor.h"
#include <vector>

namespace rgn_java::jni::avoidance::proof {
jobject publish(JNIEnv& env, jobject report) {
    auto& call = *Call::current();
    const auto cause = call.cause();
    const auto result =
        construct(env,
                  "rgn/internal/jni/motion/avoidance/NativeProofResult",
                  "(Lrgn/motion/avoidance/SeparationProof$Report;Ljava/lang/Throwable;)V",
                  report,
                  cause);
    call.resultOwnsCause(cause);
    return result;
}

const PopulationPeer& capture(JNIEnv& env, jobject snapshot, jobject epoch) {
    const auto& owner = readPeer<PopulationPeer>(
        env, snapshot, "rgn/internal/jni/motion/avoidance/NativePopulation");
    Record input(env, epoch);
    const auto world = revision(env, input, "world");
    const auto population = revision(env, input, "population");
    const auto frame = revision(env, input, "frame");
    const auto& description = owner.value.source()->description();
    if (owner.state->world != world || description.revision != population
        || description.frame != frame)
        throw Refusal{"STALE"};
    return owner;
}

rgn::AvoidancePopulation buildPopulation(JNIEnv& env,
                                         jobject actors,
                                         jobject separation,
                                         std::size_t actorCount,
                                         const rgn::NeighborDescription& description,
                                         rgn::SourceRevision world,
                                         const rgn::NeighborLimits& limits,
                                         rgn::WorkContext& context) {
    std::pmr::vector<rgn::NeighborObservation> observations(&context.memory);
    observations.reserve(actorCount);
    ListCursor cursor(env, actors);
    // A actors: O(A) sequential reads and O(A) bounded temporary storage,
    // O(1) local refs per row. The index copies its observations, and the
    // decode buffer retires before the sweep under the same quota and grant.
    for (std::size_t index = 0; index < actorCount; ++index) {
        if (!cursor.hasNext())
            throw Refusal{"INVALID"};
        LocalFrame locals(env, 48);
        if (!locals.valid())
            throw JavaException{};
        const auto actor = readSnapshotActor(env, cursor.next());
        if (actor.observation.source != world)
            throw Refusal{"STALE"};
        observations.push_back(actor);
    }
    if (cursor.hasNext())
        throw Refusal{"INVALID"};
    const auto neighbors = rgn::NeighborPopulationBuilder()
                               .observations(observations)
                               .build(description, limits, context.work, context.memory);
    if (!neighbors.source)
        throw avoidance::Refusal{neighbors.status};
    Record settings(env, separation);
    // Continuous separation uses the hull and speed limits. The population
    // still needs a valid axis for preparation, though the solver is unused.
    auto prepared = rgn::AvoidancePopulation::prepare(neighbors.source,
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
    return std::move(*prepared.population);
}
}
