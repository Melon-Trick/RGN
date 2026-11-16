// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "population.h"
#include "external_neighbors.h"
#include "../../movement/values.h"
#include "../../support/sequence.h"
#include "rgn_internal_jni_motion_avoidance_NativeNeighbors.h"
#include "rgn_internal_jni_motion_avoidance_NativePopulation.h"
#include <rgn/support/quota_resource.h>
#include <bit>
#include <vector>

namespace rgn_java::jni::avoidance {
namespace {
Kind resourceStatus(const SourceState& state, Kind kind) noexcept {
    if (state.work.exhausted())
        return Kind::workLimit;
    if (state.memory.failure() == rgn::NavigationIssue::memoryLimit)
        return Kind::memoryLimit;
    if (state.memory.failure() == rgn::NavigationIssue::allocationFailure)
        return Kind::allocationFailure;
    return kind;
}
NeighborsPeer& peer(jlong handle) {
    return *reinterpret_cast<NeighborsPeer*>(static_cast<std::uintptr_t>(handle));
}
constexpr auto controls = sizeof(NeighborsPeer) + sizeof(SourceState);
struct Facts {
    Kind status{Kind::invalidInput};
    std::optional<rgn::NeighborBuildStatistics> native;
    std::shared_ptr<SourceState> state;
    std::size_t conversion{};
    std::size_t handleBytes{controls};
    bool observeResources{true};
};
jobject result(JNIEnv& env, const Facts& facts) {
    navigation::reserveLocals(env);
    auto* call = Call::current();
    const auto cause = call->cause();
    auto kind = facts.status;
    const auto* s = facts.state.get();
    if (facts.observeResources && s)
        kind = resourceStatus(*s, kind);
    const auto report = construct(
        env,
        "rgn/motion/avoidance/NeighborSnapshot$Report",
        "(Lrgn/support/Status;Lrgn/motion/avoidance/NeighborSnapshot$Detail;JJJJJLjava/util/Optional;Ljava/util/Optional;)V",
        cause ? status(env, "CALLBACK_FAILURE") : publicStatus(env, kind),
        detail(env, kind),
        static_cast<jlong>(s ? s->work.used() : 0),
        static_cast<jlong>(s ? s->memory.resident() : 0),
        static_cast<jlong>(s ? s->memory.peak() : 0),
        static_cast<jlong>(facts.conversion),
        static_cast<jlong>(facts.handleBytes),
        optional(env, facts.native ? statistics(env, *facts.native) : nullptr),
        optional(env, cause));
    const auto finish = [&](jobject owner) {
        return construct(env,
                         "rgn/motion/avoidance/NeighborSnapshot$Build",
                         "(Lrgn/motion/avoidance/NeighborSnapshot$Report;Ljava/util/Optional;)V",
                         report,
                         optional(env, owner));
    };
    const auto output =
        kind == Kind::ready && s && s->source && !cause
            ? publishPeer(env,
                          std::make_unique<NeighborsPeer>(facts.state),
                          [&](jlong handle) {
                              return finish(
                                  construct(env,
                                            "rgn/internal/jni/motion/avoidance/NativeNeighbors",
                                            "(J)V",
                                            handle));
                          })
            : finish(nullptr);
    call->resultOwnsCause(cause);
    return output;
}

using ActorReader = rgn::NeighborObservation (*)(JNIEnv&, jobject);

std::pmr::vector<rgn::NeighborObservation>
readActors(JNIEnv& env,
           SourceState& state,
           Sequence& list,
           jobject actors,
           jint count,
           std::size_t maximumActors,
           std::pmr::memory_resource& conversion,
           ActorReader read,
           std::optional<rgn::SourceRevision> expected = {}) {
    if (count < 0)
        throw Refusal{Kind::invalidInput};
    if (static_cast<std::size_t>(count) > maximumActors)
        throw Refusal{Kind::actorLimit};
    if (!state.work.consume(count))
        throw Refusal{Kind::workLimit};
    std::pmr::vector<rgn::NeighborObservation> input(&conversion);
    input.reserve(count);
    // A actors: O(A) conversion work/payload, O(1) local JNI refs per row.
    // World provenance is validated or summarized in that same traversal with
    // O(1) state. JVM, allocator and native BVH costs are separate.
    for (jint index = 0; index < count; ++index) {
        LocalFrame frame(env, 48);
        if (!frame.valid())
            throw JavaException{};
        auto actor = read(env, list.at(actors, index));
        const auto world = actor.observation.source;
        if (expected && *expected != world)
            throw Refusal{Kind::stale};
        if (index == 0)
            state.world = world;
        else if (state.world && *state.world != world)
            state.world.reset();
        input.push_back(std::move(actor));
    }
    return input;
}

rgn::NeighborBuild buildSource(JNIEnv& env,
                               SourceState& state,
                               const rgn::NeighborDescription& description,
                               rgn::NeighborLimits limits,
                               Sequence& list,
                               jobject actors,
                               jint count,
                               std::pmr::memory_resource& conversion,
                               ActorReader read,
                               std::optional<rgn::SourceRevision> expected = {}) {
    const auto input = readActors(
        env, state, list, actors, count, limits.maximumActors, conversion, read, expected);
    return rgn::NeighborPopulationBuilder().observations(input).build(
        description, limits, state.work, state.memory);
}

constexpr auto snapshotControls = sizeof(SourceState) + sizeof(PopulationPeer);
constexpr auto snapshotInput = sizeof(SnapshotDescription)
                               + sizeof(rgn::AvoidancePopulationSettings)
                               + sizeof(rgn::NeighborLimits) + sizeof(std::uint64_t);

jobject snapshotResult(JNIEnv& env,
                       Kind kind,
                       const std::shared_ptr<SourceState>& state = {},
                       std::optional<rgn::AvoidancePopulation> population = {}) {
    if (state)
        kind = resourceStatus(*state, kind);
    const auto finish = [&](jobject peer) {
        return construct(env,
                         "rgn/motion/avoidance/AvoidanceSnapshot$Build",
                         "(Lrgn/support/Status;Ljava/util/Optional;JJJ)V",
                         publicStatus(env, kind),
                         optional(env, peer),
                         static_cast<jlong>(state ? state->work.used() : 0),
                         static_cast<jlong>(peer ? snapshotControls + state->memory.resident() : 0),
                         static_cast<jlong>(state ? snapshotControls + state->memory.peak() : 0));
    };
    if (kind != Kind::ready || !population)
        return finish(nullptr);
    return publishPeer(
        env, std::make_unique<PopulationPeer>(state, std::move(*population)), [&](jlong handle) {
            return finish(construct(
                env, "rgn/internal/jni/motion/avoidance/NativePopulation", "(J)V", handle));
        });
}
}
jobject shareSnapshot(JNIEnv& env, const std::shared_ptr<SourceState>& source, jlong bytes) {
    Facts facts;
    facts.handleBytes = sizeof(NeighborsPeer);
    facts.observeResources = false;
    if (amount(bytes) < sizeof(NeighborsPeer))
        facts.status = Kind::memoryLimit;
    else {
        // O(1) alias. The same grant/PMR remain live, with only a fixed peer
        // added. Refcount/VM and immutable source storage are separate.
        facts.state = source;
        facts.status = Kind::ready;
        facts.native = source->source->statistics();
    }
    return result(env, facts);
}
}
using namespace rgn_java::jni;
namespace avoidance = rgn_java::jni::avoidance;
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_avoidance_NativeNeighbors_buildValue(
    JNIEnv* env, jclass, jobject source, jobject actors, jobject limits) {
    return invoke<jobject>(*env, [&] {
        avoidance::Facts facts;
        Record bounded(*env, limits);
        if (avoidance::amount(bounded.wide("maximumHandleBytes")) < avoidance::controls) {
            facts.status = avoidance::Kind::memoryLimit;
            return avoidance::result(*env, facts);
        }
        facts.state = std::make_shared<avoidance::SourceState>(
            avoidance::amount(bounded.wide("work")),
            avoidance::amount(bounded.wide("maximumBytes")));
        auto& state = *facts.state;
        rgn::QuotaResource conversion(avoidance::amount(bounded.wide("maximumInputBytes")),
                                      state.memory);
        try {
            const auto description = avoidance::readDescription(*env, source);
            Sequence list(*env);
            auto built =
                avoidance::buildSource(*env,
                                       state,
                                       description,
                                       {avoidance::amount(bounded.wide("maximumActors")),
                                        avoidance::amount(bounded.wide("maximumLeafActors")),
                                        avoidance::amount(bounded.wide("maximumRetainedBytes"))},
                                       list,
                                       actors,
                                       list.count(actors),
                                       conversion,
                                       avoidance::readActor);
            facts.status = built.status;
            facts.native = built.statistics;
            state.source = std::move(built.source);
        } catch (const avoidance::Refusal& error) {
            facts.status = error.status;
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            facts.status = avoidance::Kind::memoryLimit;
        } catch (const std::bad_alloc&) {
            facts.status = avoidance::Kind::allocationFailure;
        }
        facts.conversion = conversion.peak();
        return avoidance::result(*env, facts);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_avoidance_NativePopulation_buildValue(JNIEnv* env,
                                                                   jclass,
                                                                   jobject metadata,
                                                                   jobject actors,
                                                                   jobject separation,
                                                                   jobject projection,
                                                                   jobject limits) {
    return invoke<jobject>(*env, [&] {
        using namespace avoidance;
        std::shared_ptr<SourceState> state;
        navigation::reserveLocals(*env);
        try {
            Record bounded(*env, limits);
            Sequence list(*env);
            const auto count = list.count(actors);
            if (count <= 0)
                return snapshotResult(*env, Kind::invalidInput);
            const auto actorCount = static_cast<std::size_t>(count);
            const auto maximumActors = amount(bounded.wide("maximumActors"));
            const auto wire = amount(bounded.wide("maximumWireBytes"));
            const auto memory = amount(bounded.wide("maximumBytes"));
            const auto work = amount(bounded.wide("work"));
            // O(1) preflight before the first actor read. The logical input cap
            // charges fixed input records and N decoded records. The live cap
            // charges controls and the same PMR used for conversion and the BVH.
            if (actorCount > maximumActors || wire < snapshotInput
                || actorCount > (wire - snapshotInput) / sizeof(rgn::NeighborObservation)
                || memory < snapshotControls
                || actorCount > (memory - snapshotControls) / sizeof(rgn::NeighborObservation))
                return snapshotResult(*env, Kind::memoryLimit);
            if (actorCount > work)
                return snapshotResult(*env, Kind::workLimit);
            const auto source = readSnapshotDescription(*env, metadata);
            const auto settings = readSnapshotSettings(*env, separation, projection);
            const auto bytes = memory - snapshotControls;
            state = std::make_shared<SourceState>(work, bytes);
            auto indexed =
                buildSource(*env,
                            *state,
                            source.neighbors,
                            {maximumActors, amount(bounded.wide("maximumLeafActors")), bytes},
                            list,
                            actors,
                            count,
                            state->memory,
                            readSnapshotActor,
                            source.world);
            if (!indexed.source)
                return snapshotResult(*env, indexed.status, state);
            state->source = std::move(indexed.source);
            auto built =
                rgn::AvoidancePopulation::prepare(shareSource(state), settings, state->work);
            return snapshotResult(*env, built.status, state, std::move(built.population));
        } catch (const Refusal& error) {
            return snapshotResult(*env, error.status, state);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return snapshotResult(*env, Kind::memoryLimit, state);
        } catch (const std::bad_alloc&) {
            return snapshotResult(*env, Kind::allocationFailure, state);
        }
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_avoidance_NativeNeighbors_indexedValue(
    JNIEnv* env, jclass, jobject metadata, jobject actors, jobject index, jobject limits) {
    return invoke<jobject>(*env, [&] {
        using namespace avoidance;
        Facts facts;
        Record bounded(*env, limits);
        if (amount(bounded.wide("maximumHandleBytes")) < controls) {
            facts.status = Kind::memoryLimit;
            return result(*env, facts);
        }
        facts.state = std::make_shared<SourceState>(amount(bounded.wide("work")),
                                                    amount(bounded.wide("maximumBytes")));
        auto& state = *facts.state;
        try {
            auto description = readDescription(*env, metadata);
            Sequence list(*env);
            // Decode directly into retained storage. The external source
            // adopts this vector with the same allocator, without copying.
            auto observations = readActors(*env,
                                           state,
                                           list,
                                           actors,
                                           list.count(actors),
                                           amount(bounded.wide("maximumActors")),
                                           state.memory,
                                           readActor);
            auto built = buildExternalNeighbors(*env,
                                                index,
                                                state,
                                                std::move(description),
                                                std::move(observations),
                                                amount(bounded.wide("maximumResults")));
            facts.status = built.status;
            facts.native = built.statistics;
            state.source = std::move(built.source);
        } catch (const Refusal& error) {
            facts.status = error.status;
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            facts.status = Kind::memoryLimit;
        } catch (const std::bad_alloc&) {
            facts.status = Kind::allocationFailure;
        }
        return result(*env, facts);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_avoidance_NativeNeighbors_shareValue(
    JNIEnv* env, jclass, jlong handle, jlong bytes) {
    return invoke<jobject>(
        *env, [&] { return avoidance::shareSnapshot(*env, avoidance::peer(handle).state, bytes); });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_avoidance_NativeNeighbors_inspectValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto& state = *avoidance::peer(handle).state;
        return construct(
            *env,
            "rgn/motion/avoidance/NeighborSnapshot$Info",
            "(Lrgn/motion/avoidance/NeighborSnapshot$Description;Ljava/util/Optional;Lrgn/motion/avoidance/NeighborSnapshot$Statistics;JJJ)V",
            avoidance::description(*env, state.source->description()),
            optional(*env, state.world ? movement::revision(*env, *state.world) : nullptr),
            avoidance::statistics(*env, state.source->statistics()),
            static_cast<jlong>(state.work.used()),
            static_cast<jlong>(state.memory.resident()),
            static_cast<jlong>(state.memory.peak()));
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_avoidance_NativeNeighbors_actorValue(
    JNIEnv* env, jclass, jlong handle, jlong index) {
    return invoke<jobject>(*env, [&] {
        const auto data = avoidance::peer(handle).state->source->observations();
        const auto i = avoidance::amount(index);
        return optional(*env, i < data.size() ? avoidance::actor(*env, data[i]) : nullptr);
    });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_motion_avoidance_NativeNeighbors_destroyValue(
    JNIEnv* env, jclass, jlong handle) {
    invoke<bool>(*env, [&] {
        delete &avoidance::peer(handle);
        return true;
    });
}
