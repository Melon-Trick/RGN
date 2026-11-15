// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "access.h"
#include "../../motion/avoidance/separation_proof.h"
#include "../../geometry/values.h"
#include "../../movement/values.h"
#include "../../support/list_cursor.h"
#include "../../support/sequence.h"
#include <rgn/motion/coordination.h>
#include <bit>
#include <cmath>
#include <vector>

namespace rgn_java::jni::navigation::execution::group {
using avoidance::proof::Refusal;
using avoidance::proof::revision;
using avoidance::proof::buildPopulation;
inline void typed(JNIEnv& env, jobject value, const char* name) {
    const auto type = checked(env, env.FindClass(name));
    requireInstance(env, value, type);
    env.DeleteLocalRef(type);
}
inline std::size_t amount(jlong value) {
    return avoidance::amount(value);
}
inline std::size_t count(Sequence& sequence,
                         jobject values,
                         std::size_t maximum,
                         std::size_t bytes,
                         std::size_t elementBytes) {
    const auto size = sequence.count(values);
    if (size < 0)
        throw Refusal{"INVALID"};
    const auto result = static_cast<std::size_t>(size);
    if (result > maximum || result > bytes / elementBytes)
        throw Refusal{"MEMORY_LIMIT"};
    return result;
}
inline void charge(rgn::WorkBudget& work, std::size_t count) {
    if (!work.consume(count))
        throw Refusal{"WORK_LIMIT"};
}
struct Member {
    std::size_t index;
    double error;
    rgn::SourceRevision execution;
    std::uint64_t sequence;
};
template <class Function>
void readMembers(JNIEnv& env,
                 jobject values,
                 std::size_t count,
                 std::size_t actors,
                 const char* type,
                 const char* sequenceField,
                 Function&& visit) {
    ListCursor cursor(env, values);
    const auto facade =
        checked(env, env.FindClass("rgn/internal/jni/navigation/execution/BoundExecution"));
    const auto unwrap = checked(
        env,
        env.GetStaticMethodID(
            facade,
            "nativeOwner",
            "(Lrgn/navigation/execution/MovementExecution;)Lrgn/internal/jni/navigation/execution/NativeExecution$Owner;"));
    std::optional<std::size_t> previous;
    for (std::size_t index = 0; index < count; ++index) {
        if (!cursor.hasNext())
            throw Refusal{"INVALID"};
        LocalFrame locals(env, 48);
        if (!locals.valid())
            throw JavaException{};
        const auto value = cursor.next();
        typed(env, value, type);
        Record input(env, value);
        const auto actor = input.integer("actorIndex");
        const auto error = input.number("trackingError");
        const auto number = std::bit_cast<std::uint64_t>(input.wide(sequenceField));
        if (actor < 0 || static_cast<std::size_t>(actor) >= actors
            || (previous && static_cast<std::size_t>(actor) <= *previous) || !std::isfinite(error)
            || error < 0 || !number)
            throw Refusal{"INVALID"};
        const auto key =
            movement::readRevision(env, input.object("execution", "Lrgn/support/Revision;"));
        const auto owner = env.CallStaticObjectMethod(
            facade, unwrap, input.object("owner", "Lrgn/navigation/execution/MovementExecution;"));
        pending(env);
        detail::withOwner(env, owner, [&](auto& authority) {
            visit(input, authority, Member{static_cast<std::size_t>(actor), error, key, number});
        });
        previous = static_cast<std::size_t>(actor);
    }
    if (cursor.hasNext())
        throw Refusal{"INVALID"};
    env.DeleteLocalRef(facade);
}
template <class Owner>
rgn::MovementWorld& liveWorld(Owner& owner) {
    if constexpr (std::is_same_v<Owner, SessionPeer>)
        owner.live->reset();
    else
        owner.world->reset();
    return detail::world(owner);
}
template <bool captureCause = false, class Capture, class Verify>
jobject shared(JNIEnv& env,
               jobject snapshot,
               jobject epoch,
               jobject values,
               jobject bounded,
               std::size_t memberBytes,
               Capture&& capture,
               Verify&& verify) {
    return invoke<jobject>(env, [&] {
        return avoidance::proof::run<captureCause>(
            env, bounded, [&](const auto& limits, rgn::WorkContext& context) {
                const auto& owner = avoidance::proof::capture(env, snapshot, epoch);
                const auto& population = owner.value;
                const auto world = *owner.state->world;
                const auto& description = population.source()->description();
                Sequence sequence(env);
                const auto memberCount =
                    count(sequence, values, limits.members, limits.bytes, memberBytes);
                const auto actors = population.source()->observations().size();
                if (memberCount < 2 || memberCount > actors)
                    throw Refusal{"INVALID"};
                auto members = capture(memberCount, actors, world, description.sampledAt, context);
                return verify(population, members, limits.native(), context);
            });
    });
}
template <bool captureCause = false, class Capture, class Verify>
jobject raw(JNIEnv& env,
            jobject metadata,
            jobject actors,
            jobject values,
            jobject separation,
            jobject bounded,
            std::size_t memberBytes,
            Capture&& capture,
            Verify&& verify) {
    return invoke<jobject>(env, [&] {
        return avoidance::proof::run<captureCause>(
            env, bounded, [&](const auto& limits, rgn::WorkContext& context) {
                Record bounds(env, bounded);
                Sequence sequence(env);
                const auto actorCount = count(sequence,
                                              actors,
                                              amount(bounds.wide("maximumActors")),
                                              limits.bytes,
                                              sizeof(rgn::NeighborObservation));
                const auto memberCount =
                    count(sequence, values, limits.members, limits.bytes, memberBytes);
                if (memberCount < 2 || memberCount > actorCount)
                    throw Refusal{"INVALID"};
                Record input(env, metadata);
                const auto world = revision(env, input, "world");
                const auto population = revision(env, input, "population");
                const auto frame = revision(env, input, "frame");
                const auto coverage =
                    geometry::bounds(env, input.object("coverage", "Lrgn/geometry/Bounds;"));
                if (!coverage)
                    throw Refusal{"INVALID"};
                charge(context.work, actorCount);
                const rgn::NeighborDescription description{population,
                                                           frame,
                                                           input.number("sampledAt"),
                                                           input.number("validUntil"),
                                                           coverage};
                auto members =
                    capture(memberCount, actorCount, world, description.sampledAt, context);
                const auto prepared = buildPopulation(env,
                                                      actors,
                                                      separation,
                                                      actorCount,
                                                      description,
                                                      world,
                                                      {amount(bounds.wide("maximumActors")),
                                                       amount(bounds.wide("maximumLeafActors")),
                                                       limits.bytes},
                                                      context);
                return verify(prepared, members, limits.native(), context);
            });
    });
}
}
