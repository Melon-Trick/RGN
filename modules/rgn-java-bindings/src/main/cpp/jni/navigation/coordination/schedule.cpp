// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "schedule.h"
#include "../search/registry.h"
#include "../values.h"
#include "../../movement/values.h"
#include "../../support/list_cursor.h"
#include "../../support/sequence.h"
#include "../../support/text.h"
#include "raw_values.h"
#include "rgn_internal_jni_coordination_NativeCoordinationSchedule.h"
#include <rgn/planning/search_registry.h>
#include <rgn/support/quota_resource.h>
#include <algorithm>
#include <array>
#include <vector>

namespace rgn_java::jni::navigation::coordination {
SchedulePeer& schedulePeer(jlong handle) {
    return *reinterpret_cast<SchedulePeer*>(static_cast<std::uintptr_t>(handle));
}

SchedulePeer::SchedulePeer(JNIEnv& env,
                           jobject source,
                           std::size_t callback,
                           std::size_t bytes,
                           std::size_t steps,
                           std::uint64_t maximumWork)
    : work(maximumWork), storage(bytes, *std::pmr::new_delete_resource()),
      world(env, source, callback), routes(&storage), legs(&storage), subgroups(&storage),
      progress(&storage), path(&storage), maximumPathSteps(steps) {}

rgn::SearchReport SchedulePeer::report() const noexcept {
    auto value = query ? query->report() : selected;
    if (callbackFailed) {
        value.status = rgn::SearchStatus::callbackFailure;
        value.pathSize = 0;
    }
    return value;
}

rgn::SearchReport SchedulePeer::advance(std::uint64_t maximum) {
    if (query && !callbackFailed) {
        static_cast<void>(query->advance(maximum));
        // A later revision check can return stale after dispatch skips a
        // failed Java call. Preserve the original cause and terminal phase.
        callbackFailed = Call::current()->failed();
    }
    return report();
}

rgn::SearchSourceStatus SchedulePeer::select() {
    using Status = rgn::SearchSourceStatus;
    if (callbackFailed)
        return Status::callbackFailure;
    if (schedule->revision() != report().revision)
        return Status::stale;
    if (!query)
        return Status::ready;
    auto result = query->report();
    if (result.status != rgn::SearchStatus::found || !result.pathSize)
        return Status::invalid;
    if (result.pathSize > maximumPathSteps)
        return Status::stateLimit;
    // Copy only the K selected nodes, with O(K) retained bytes and no second
    // path copy. The query owns the output work check; the result remains
    // retryable after a transport failure, using the original grant.
    std::pmr::vector<rgn::SearchPathStep> staged(&storage);
    staged.resize(result.pathSize);
    const auto copied = query->copyPath(staged);
    if (Call::current()->failed()) {
        callbackFailed = true;
        return Status::callbackFailure;
    }
    switch (copied) {
        case rgn::SearchCopyStatus::copied:
            selected = query->report();
            selected.statistics.residentBytes = 0;
            path.swap(staged);
            query.reset();
            return Status::ready;
        case rgn::SearchCopyStatus::stale:
            return Status::stale;
        case rgn::SearchCopyStatus::workLimit:
            return Status::workLimit;
        case rgn::SearchCopyStatus::notReady:
            switch (query->report().status) {
                case rgn::SearchStatus::memoryLimit:
                    return Status::memoryLimit;
                case rgn::SearchStatus::allocationFailure:
                    return Status::allocationFailure;
                case rgn::SearchStatus::numericRange:
                    return Status::numericRange;
                case rgn::SearchStatus::callbackFailure:
                    return Status::callbackFailure;
                default:
                    return Status::invalid;
            }
        case rgn::SearchCopyStatus::bufferTooSmall:
            return Status::invalid;
    }
    return Status::invalid;
}

namespace {
using Availability = rgn::SearchSourceStatus;
using raw::values::copyValue;

struct Refusal {
    Availability status;
};

void charge(rgn::WorkBudget& work, std::size_t count) {
    if (!work.consume(count))
        throw Refusal{Availability::workLimit};
}

std::size_t count(Sequence& sequence, jobject list) {
    const auto length = sequence.count(list);
    if (length < 0)
        throw Refusal{Availability::invalid};
    return static_cast<std::size_t>(length);
}

template <class Function>
void visit(JNIEnv& env, jobject values, std::size_t length, const char* type, Function&& read) {
    const auto expected = checked(env, env.FindClass(type));
    ListCursor cursor(env, values);
    for (std::size_t i = 0; i < length; ++i) {
        if (!cursor.hasNext())
            throw Refusal{Availability::invalid};
        LocalFrame frame(env, 40);
        if (!frame.valid())
            throw JavaException{};
        const auto value = cursor.next();
        requireInstance(env, value, expected);
        read(value);
    }
    env.DeleteLocalRef(expected);
    if (cursor.hasNext())
        throw Refusal{Availability::invalid};
}

void captureRoutes(JNIEnv& env, SchedulePeer& peer, jobject values, std::size_t maximumMembers) {
    Sequence sequence(env);
    const auto members = count(sequence, values);
    if (!members)
        throw Refusal{Availability::invalid};
    if (members > maximumMembers)
        throw Refusal{Availability::stateLimit};
    charge(peer.work, members);
    peer.routes.reserve(members);
    peer.legs.reserve(members);
    peer.progress.resize(members);
    std::pmr::vector<std::uint64_t> bodies(&peer.storage);
    bodies.reserve(members);
    // A routes with S total states: O(S + A log A) validation work,
    // O(S + A) retained route/decoder data and O(A) temporary IDs. Each
    // list is traversed once (including linked lists); JVM costs are separate.
    visit(env, values, members, "rgn/coordination/CoordinationSchedule$Route", [&](jobject value) {
        Record input(env, value);
        const auto states = input.object("states", "Ljava/util/List;");
        const auto legs = input.object("legModels", "Ljava/util/List;");
        const auto holds = input.object("holdModels", "Ljava/util/List;");
        const auto stateCount = count(sequence, states);
        const auto legCount = count(sequence, legs);
        if (!stateCount || stateCount - 1 != legCount || stateCount != count(sequence, holds))
            throw Refusal{Availability::invalid};
        charge(peer.work, stateCount);
        charge(peer.work, stateCount);
        charge(peer.work, legCount);
        auto& route = peer.routes.emplace_back(peer.storage);
        route.body.value = std::bit_cast<std::uint64_t>(input.wide("body"));
        bodies.push_back(route.body.value);
        peer.legs.push_back(legCount);
        route.states.reserve(stateCount);
        route.legModels.reserve(legCount);
        route.holdModels.reserve(stateCount);
        const auto model = [&](jobject revision) {
            const auto result = movement::readRevision(env, revision);
            if (!result.identity || !result.revision)
                throw Refusal{Availability::invalid};
            return result;
        };
        visit(env, states, stateCount, "rgn/movement/State", [&](jobject state) {
            const auto result = movement::readState(env, state);
            if (!result.position.finite() || !result.velocity.finite())
                throw Refusal{Availability::invalid};
            route.states.push_back(result);
        });
        visit(env, legs, legCount, "rgn/support/Revision", [&](jobject value) {
            route.legModels.push_back(model(value));
        });
        visit(env, holds, stateCount, "rgn/support/Revision", [&](jobject value) {
            route.holdModels.push_back(model(value));
        });
    });
    std::sort(bodies.begin(), bodies.end(), [&](auto a, auto b) {
        charge(peer.work, 1);
        return a < b;
    });
    charge(peer.work, members - 1);
    if (std::adjacent_find(bodies.begin(), bodies.end()) != bodies.end())
        throw Refusal{Availability::invalid};
}

rgn::CoordinationScheduleSettings settings(JNIEnv& env, SchedulePeer& peer, Record& input) {
    const auto members = size(input.integer("maximumMembers"));
    const auto slots = size(input.wide("maximumSlots"));
    const auto automatic = size(input.wide("maximumAutomaticSubgroups"));
    const auto masks = static_cast<jlongArray>(input.object("subgroupMasks", "[J"));
    required(env, masks);
    const auto length = env.GetArrayLength(masks);
    pending(env);
    charge(peer.work, static_cast<std::size_t>(length));
    peer.subgroups.reserve(static_cast<std::size_t>(length));
    std::array<jlong, 32> buffer;
    for (jsize start = 0; start < length;) {
        const auto block = std::min(static_cast<jsize>(buffer.size()), length - start);
        env.GetLongArrayRegion(masks, start, block, buffer.data());
        pending(env);
        for (jsize offset = 0; offset < block; ++offset)
            peer.subgroups.push_back({std::bit_cast<std::uint64_t>(buffer[offset])});
        start += block;
    }
    return {input.number("startTime"),
            input.number("slotDuration"),
            input.number("clockTolerance"),
            members,
            slots,
            input.flag("simultaneous"),
            input.flag("progressingPrefix"),
            peer.subgroups,
            automatic};
}

jobject resources(JNIEnv& env, const SchedulePeer* peer, bool retains = true) {
    return construct(env,
                     "rgn/coordination/CoordinationSchedule$Resources",
                     "(JJJJ)V",
                     static_cast<jlong>(peer ? peer->work.used() : 0),
                     static_cast<jlong>(peer && retains ? peer->storage.resident() : 0),
                     static_cast<jlong>(peer ? peer->storage.peak() : 0),
                     static_cast<jlong>(sizeof(SchedulePeer)));
}

jobject build(JNIEnv& env, Availability status, const SchedulePeer* peer, jobject owner = nullptr) {
    return construct(
        env,
        "rgn/coordination/CoordinationSchedule$Build",
        "(Lrgn/navigation/search/SearchSpace$Availability;Lrgn/coordination/CoordinationSchedule$Resources;Ljava/util/Optional;)V",
        copyValue(env, status),
        resources(env, peer, owner != nullptr),
        optional(env, owner));
}

Availability creationStatus(rgn::SearchCreationStatus status) {
    using enum rgn::SearchCreationStatus;
    switch (status) {
        case ready:
            return Availability::ready;
        case unknownStrategy:
            return Availability::unsupported;
        case allocationFailure:
            return Availability::allocationFailure;
        case callbackFailure:
            return Availability::callbackFailure;
        case invalidFactory:
            return Availability::invalid;
    }
    return Availability::invalid;
}

jobject open(JNIEnv& env,
             jobject world,
             jobject rev,
             jobject routes,
             jobject config,
             jobject strategy,
             jstring strategyKey,
             jobject selectedRegistry,
             jobject limits) {
    Record budget(env, limits);
    if (size(budget.wide("maximumControlBytes")) < sizeof(SchedulePeer))
        return build(env, Availability::memoryLimit, nullptr);
    std::unique_ptr<SchedulePeer> peer;
    const auto refused = [&](Availability status) { return build(env, status, peer.get()); };
    try {
        const auto storageBytes = size(budget.wide("maximumStorageBytes"));
        peer = std::make_unique<SchedulePeer>(env,
                                              world,
                                              size(budget.wide("maximumCallbackBytes")),
                                              storageBytes,
                                              size(budget.integer("maximumPathSteps")),
                                              size(budget.wide("work")));
        {
            const auto registry = captureStaticRegistry(env, selectedRegistry);
            std::pmr::vector<char> encodedKey(&peer->storage);
            std::string_view key;
            if (selectedRegistry) {
                // U UTF-16 units and K UTF-8 bytes: O(U+K) work and K temporary
                // bytes against the calendar's original caps. The registry alias
                // is O(1); key lookup and factory execution have their own costs.
                encodedKey = readText(env, strategyKey, storageBytes, &peer->work, peer->storage);
                if (encodedKey.empty())
                    return refused(Availability::invalid);
                key = {encodedKey.data(), encodedKey.size()};
                if (!registry->contains(key))
                    return refused(Availability::unsupported);
            } else {
                const auto dijkstra = enumMatches(env,
                                                  strategy,
                                                  "rgn/navigation/search/SearchStrategy",
                                                  "DIJKSTRA",
                                                  "Lrgn/navigation/search/SearchStrategy;");
                key = dijkstra ? rgn::searchAlgorithms::dijkstra : rgn::searchAlgorithms::aStar;
            }
            Record input(env, config);
            const auto setup = settings(env, *peer, input);
            captureRoutes(env, *peer, routes, setup.maximumMembers);
            auto created = rgn::CoordinationSchedule::build(
                peer->world, peer->legs, setup, movement::readRevision(env, rev), peer->work);
            if (!created.schedule)
                return refused(created.status);
            peer->schedule.emplace(std::move(*created.schedule));
            Record search(env,
                          budget.object("search", "Lrgn/navigation/search/SearchQuery$Limits;"));
            auto result = registry->create(key,
                                           *peer->schedule,
                                           {},
                                           peer->work,
                                           {size(search.wide("maximumStates")),
                                            size(search.wide("maximumQueuedEntries")),
                                            size(search.wide("maximumBytes"))},
                                           *std::pmr::new_delete_resource());
            if (!result.query)
                return refused(creationStatus(result.status));
            if (Call::current()->failed())
                return refused(Availability::callbackFailure);
            peer->query = std::move(result.query);
        }
        auto* facts = peer.get();
        return publishPeer(env, std::move(peer), [&](jlong handle) {
            return build(env,
                         Availability::ready,
                         facts,
                         construct(env,
                                   "rgn/internal/jni/coordination/NativeCoordinationSchedule",
                                   "(J)V",
                                   handle));
        });
    } catch (const Refusal& refusal) {
        return refused(refusal.status);
    } catch (const TextError& error) {
        switch (error.failure) {
            case TextFailure::memoryLimit:
                return refused(Availability::memoryLimit);
            case TextFailure::workLimit:
                return refused(Availability::workLimit);
            case TextFailure::invalid:
                return refused(Availability::invalid);
        }
        return refused(Availability::invalid);
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        return refused(Availability::memoryLimit);
    } catch (const std::bad_alloc&) {
        return refused(Availability::allocationFailure);
    }
}

jobject report(JNIEnv& env, const SchedulePeer& peer, const rgn::SearchReport& value) {
    return construct(
        env,
        "rgn/coordination/CoordinationSchedule$Search",
        "(Lrgn/support/Revision;Lrgn/navigation/search/SearchQuery$Phase;JDLrgn/navigation/search/SearchQuery$Statistics;Lrgn/coordination/CoordinationSchedule$Resources;)V",
        movement::revision(env, value.revision),
        searchPhaseValue(env, value.status),
        static_cast<jlong>(value.pathSize),
        value.cost,
        searchStatistics(env, value.statistics),
        resources(env, &peer));
}

jobject readSlot(JNIEnv& env, SchedulePeer& peer, std::size_t index) {
    auto read =
        peer.path.empty()
            ? rgn::CoordinationSlotRead{Availability::invalid, {}}
            : peer.schedule->readSlot(peer.selected, peer.path, index, peer.progress, peer.work);
    jobject value{};
    if (read.slot) {
        if (peer.work.consume(peer.progress.size()))
            value = slotValue(env, *read.slot);
        else
            read.status = Availability::workLimit;
    }
    return construct(
        env,
        "rgn/coordination/CoordinationSchedule$SlotRead",
        "(Lrgn/navigation/search/SearchSpace$Availability;Ljava/util/Optional;Lrgn/coordination/CoordinationSchedule$Resources;)V",
        copyValue(env, read.status),
        optional(env, value),
        resources(env, &peer));
}
}
}

using namespace rgn_java::jni;
namespace coordination = rgn_java::jni::navigation::coordination;
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_coordination_NativeCoordinationSchedule_openValue(JNIEnv* env,
                                                                        jclass,
                                                                        jobject world,
                                                                        jobject rev,
                                                                        jobject routes,
                                                                        jobject config,
                                                                        jobject strategy,
                                                                        jstring strategyKey,
                                                                        jobject registry,
                                                                        jobject limits) {
    return invoke<jobject>(*env, [&] {
        return coordination::open(
            *env, world, rev, routes, config, strategy, strategyKey, registry, limits);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_coordination_NativeCoordinationSchedule_readValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto& peer = coordination::schedulePeer(handle);
        return coordination::report(*env, peer, peer.report());
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_coordination_NativeCoordinationSchedule_advanceValue(JNIEnv* env,
                                                                           jclass,
                                                                           jlong handle,
                                                                           jlong maximum) {
    return invoke<jobject>(*env, [&] {
        auto& peer = coordination::schedulePeer(handle);
        const auto expansions = navigation::size(maximum);
        return coordination::report(*env, peer, peer.advance(expansions));
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_coordination_NativeCoordinationSchedule_selectValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        using Status = rgn::SearchSourceStatus;
        auto& peer = coordination::schedulePeer(handle);
        auto status = Status::ready;
        try {
            status = peer.select();
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            status = Status::memoryLimit;
        } catch (const std::bad_alloc&) {
            status = Status::allocationFailure;
        }
        return coordination::copyValue(*env, status);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_coordination_NativeCoordinationSchedule_slotValue(
    JNIEnv* env, jclass, jlong handle, jlong index) {
    return invoke<jobject>(*env, [&] {
        return coordination::readSlot(
            *env, coordination::schedulePeer(handle), navigation::size(index));
    });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_coordination_NativeCoordinationSchedule_destroyValue(
    JNIEnv* env, jclass, jlong handle) {
    invoke<bool>(*env, [&] {
        delete &coordination::schedulePeer(handle);
        return true;
    });
}
