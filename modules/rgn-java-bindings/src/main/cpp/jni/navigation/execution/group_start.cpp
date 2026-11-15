// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "access.h"
#include "../../motion/avoidance/population.h"
#include "../../geometry/values.h"
#include "../../movement/values.h"
#include "../../support/sequence.h"
#include "rgn_internal_jni_coordination_NativeGroupStart.h"
#include <rgn/navigation/coordination.h>
#include <bit>
#include <cmath>
#include <vector>

namespace rgn_java::jni::navigation::execution {
namespace {
struct Refusal {
    const char* status;
};
void typed(JNIEnv& env, jobject value, const char* name) {
    const auto type = checked(env, env.FindClass(name));
    requireInstance(env, value, type);
    env.DeleteLocalRef(type);
}
std::size_t amount(jlong value) {
    return avoidance::amount(value);
}
rgn::SourceRevision revision(JNIEnv& env, Record& value, const char* name) {
    const auto result = movement::readRevision(env, value.object(name, "Lrgn/support/Revision;"));
    if (!result.identity || !result.revision)
        throw Refusal{"INVALID"};
    return result;
}
struct Limits {
    std::uint64_t work;
    std::size_t bytes, members, neighbors;
    unsigned subdivision;
    explicit Limits(JNIEnv& env, jobject value) {
        Record input(env, value);
        work = amount(input.wide("work"));
        bytes = amount(input.wide("maximumBytes"));
        members = amount(input.wide("maximumMembers"));
        neighbors = amount(input.wide("maximumNeighbors"));
        const auto depth = input.integer("maximumSubdivision");
        if (depth < 0)
            throw Refusal{"INVALID"};
        subdivision = static_cast<unsigned>(depth);
    }
    rgn::CoordinationLimits native() const noexcept {
        return {members, neighbors, bytes, subdivision};
    }
};
template <class Function>
jobject proof(JNIEnv& env, jobject bounded, Function&& operation) {
    const Limits limits(env, bounded);
    rgn::WorkBudget work(limits.work);
    rgn::QuotaResource memory(limits.bytes, *std::pmr::new_delete_resource());
    rgn::WorkContext context{work, memory};
    const auto finish = [&](jobject outcome) {
        if (work.exhausted())
            outcome = status(env, "WORK_LIMIT");
        else if (memory.exhausted())
            outcome = status(env, "MEMORY_LIMIT");
        else if (memory.allocationFailed())
            outcome = status(env, "ALLOCATION_FAILURE");
        return construct(env,
                         "rgn/motion/avoidance/SeparationProof$Report",
                         "(Lrgn/support/Status;JJ)V",
                         outcome,
                         static_cast<jlong>(work.used()),
                         static_cast<jlong>(memory.peak()));
    };
    try {
        return finish(movement::publicStatus(env, operation(limits, context)));
    } catch (const Refusal& failed) {
        return finish(status(env, failed.status));
    } catch (const avoidance::Refusal& failed) {
        return finish(avoidance::publicStatus(env, failed.status));
    } catch (const std::bad_alloc&) {
        return finish(status(env, "ALLOCATION_FAILURE"));
    }
}
std::size_t count(Sequence& sequence,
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
void charge(rgn::WorkBudget& work, std::size_t count) {
    if (!work.consume(count))
        throw Refusal{"WORK_LIMIT"};
}
std::pmr::vector<rgn::CoordinatedStart> members(JNIEnv& env,
                                                jobject values,
                                                std::size_t count,
                                                std::size_t actors,
                                                rgn::SourceRevision world,
                                                rgn::WorkContext& context) {
    charge(context.work, count);
    Sequence sequence(env);
    const auto facade =
        checked(env, env.FindClass("rgn/internal/jni/navigation/execution/BoundExecution"));
    const auto unwrap = checked(
        env,
        env.GetStaticMethodID(
            facade,
            "nativeOwner",
            "(Lrgn/navigation/execution/MovementExecution;)Lrgn/internal/jni/navigation/execution/NativeExecution$Owner;"));
    std::pmr::vector<rgn::CoordinatedStart> result(&context.memory);
    result.reserve(count);
    std::optional<std::size_t> previous;
    for (std::size_t index = 0; index < count; ++index) {
        LocalFrame locals(env, 48);
        if (!locals.valid())
            throw JavaException{};
        const auto value = sequence.at(values, static_cast<jint>(index));
        typed(env, value, "rgn/coordination/GroupStart$Member");
        Record input(env, value);
        const auto actor = input.integer("actorIndex");
        const auto error = input.number("trackingError");
        const auto number = std::bit_cast<std::uint64_t>(input.wide("sequence"));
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
            const auto view = detail::currentView(authority);
            if (!view.pending)
                throw Refusal{"ABSENT"};
            const auto& command = *view.pending;
            if constexpr (std::is_same_v<std::decay_t<decltype(authority)>, SessionPeer>)
                authority.live->reset();
            else
                authority.world->reset();
            auto& worldView = detail::world(authority);
            if (command.sequence() != number || command.execution() != key
                || command.candidate().sourceRevision() != world || worldView.revision() != world)
                throw Refusal{"STALE"};
            if (!view.report || view.report->phase != rgn::ExecutionPhase::awaitingReceipt
                || view.report->interruptionRequested
                || view.report->problem.issue != rgn::ExecutionIssue::none)
                throw Refusal{"REFUSED"};
            const auto checked = rgn::checkCoordinatedStart(command);
            if (checked != rgn::MovementStatus::ready) {
                if (checked == rgn::MovementStatus::stale)
                    throw Refusal{"STALE"};
                if (checked == rgn::MovementStatus::unsupported)
                    throw Refusal{"UNSUPPORTED"};
                throw Refusal{"REFUSED"};
            }
            const auto* steering = dynamic_cast<rgn::SteeringMovementWorld*>(&worldView);
            result.push_back({static_cast<std::size_t>(actor),
                              command,
                              error,
                              steering ? std::optional{steering->steeringFrame()} : std::nullopt});
        });
        previous = static_cast<std::size_t>(actor);
    }
    env.DeleteLocalRef(facade);
    return result;
}
}
}

using namespace rgn_java::jni;
namespace group = rgn_java::jni::navigation::execution;
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_coordination_NativeGroupStart_verifySharedValue(
    JNIEnv* env, jclass, jobject snapshot, jobject epoch, jobject values, jobject bounded) {
    return invoke<jobject>(*env, [&] {
        return group::proof(*env, bounded, [&](const auto& limits, rgn::WorkContext& context) {
            const auto& owner = readPeer<avoidance::PopulationPeer>(
                *env, snapshot, "rgn/internal/jni/motion/avoidance/NativePopulation");
            const auto& population = owner.value;
            Record input(*env, epoch);
            const auto world = group::revision(*env, input, "world");
            const auto source = group::revision(*env, input, "population");
            const auto frame = group::revision(*env, input, "frame");
            const auto& description = population.source()->description();
            if (owner.state->world != world || description.revision != source
                || description.frame != frame)
                throw group::Refusal{"STALE"};
            Sequence sequence(*env);
            const auto count = group::count(
                sequence, values, limits.members, limits.bytes, sizeof(rgn::CoordinatedStart));
            const auto actors = population.source()->observations().size();
            if (count < 2 || count > actors)
                throw group::Refusal{"INVALID"};
            auto members = group::members(*env, values, count, actors, world, context);
            return rgn::verifyCoordinatedStarts(population, members, limits.native(), context)
                .status;
        });
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_coordination_NativeGroupStart_verifyRawValue(JNIEnv* env,
                                                                   jclass,
                                                                   jobject metadata,
                                                                   jobject actors,
                                                                   jobject values,
                                                                   jobject separation,
                                                                   jobject bounded) {
    return invoke<jobject>(*env, [&] {
        return group::proof(*env, bounded, [&](const auto& limits, rgn::WorkContext& context) {
            Record bounds(*env, bounded);
            Sequence sequence(*env);
            const auto actorCount = group::count(sequence,
                                                 actors,
                                                 group::amount(bounds.wide("maximumActors")),
                                                 limits.bytes,
                                                 sizeof(rgn::NeighborObservation));
            const auto memberCount = group::count(
                sequence, values, limits.members, limits.bytes, sizeof(rgn::CoordinatedStart));
            if (memberCount < 2 || memberCount > actorCount)
                throw group::Refusal{"INVALID"};
            Record input(*env, metadata);
            const auto world = group::revision(*env, input, "world");
            const auto population = group::revision(*env, input, "population");
            const auto frame = group::revision(*env, input, "frame");
            const auto coverage =
                geometry::bounds(*env, input.object("coverage", "Lrgn/geometry/Bounds;"));
            if (!coverage)
                throw group::Refusal{"INVALID"};
            group::charge(context.work, actorCount);
            auto members = group::members(*env, values, memberCount, actorCount, world, context);
            std::pmr::vector<rgn::NeighborObservation> observations(&context.memory);
            observations.reserve(actorCount);
            // A+G record decodes and O(1) local refs per row; List.get/VM costs
            // are separate. Input, index and proof share one PMR cap/work grant.
            // No owner/index is retained or published by the raw proof.
            for (std::size_t index = 0; index < actorCount; ++index) {
                LocalFrame locals(*env, 48);
                if (!locals.valid())
                    throw JavaException{};
                const auto value = sequence.at(actors, static_cast<jint>(index));
                group::typed(*env, value, "rgn/motion/avoidance/AvoidanceSnapshot$Actor");
                Record actor(*env, value);
                const auto observation = movement::readObservation(
                    *env, actor.object("observation", "Lrgn/movement/Observation;"));
                if (observation.source != world)
                    throw group::Refusal{"STALE"};
                const auto envelope =
                    geometry::bounds(*env, actor.object("envelope", "Lrgn/geometry/Bounds;"));
                if (!envelope)
                    throw group::Refusal{"INVALID"};
                observations.push_back({observation,
                                        *envelope,
                                        actor.flag("hasVelocity")
                                            ? rgn::NeighborKnowledge::linearVelocity
                                            : rgn::NeighborKnowledge::positionOnly,
                                        {}});
            }
            const auto neighbors = rgn::NeighborPopulationBuilder()
                                       .observations(observations)
                                       .build({population,
                                               frame,
                                               input.number("sampledAt"),
                                               input.number("validUntil"),
                                               coverage},
                                              {group::amount(bounds.wide("maximumActors")),
                                               group::amount(bounds.wide("maximumLeafActors")),
                                               limits.bytes},
                                              context.work,
                                              context.memory);
            if (!neighbors.source)
                throw avoidance::Refusal{neighbors.status};
            Record settings(*env, separation);
            // Canonical nonzero axis/zero coefficients satisfy population setup;
            // this operation uses continuous separation, never the ORCA solver.
            const auto prepared =
                rgn::AvoidancePopulation::prepare(neighbors.source,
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
            return rgn::verifyCoordinatedStarts(
                       *prepared.population, members, limits.native(), context)
                .status;
        });
    });
}
