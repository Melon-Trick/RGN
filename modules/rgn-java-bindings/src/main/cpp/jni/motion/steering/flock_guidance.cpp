// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "values.h"
#include "../avoidance/population.h"
#include "../../geometry/values.h"
#include "../../movement/values.h"
#include "../../support/sequence.h"
#include "rgn_internal_jni_motion_steering_NativePopulationGuidance.h"
#include <rgn/motion/flock.h>
#include <rgn/support/quota_resource.h>
#include <algorithm>
#include <array>
#include <bit>
#include <vector>

namespace rgn_java::jni::steering {
namespace {
using Kind = rgn::NeighborStatus;

struct Limits {
    std::size_t work, groupBytes, scratchBytes, candidates, wireBytes;
};

Limits readLimits(JNIEnv& env, jobject value) {
    Record limits(env, value);
    return {amount(limits.wide("work")),
            amount(limits.wide("maximumGroupBytes")),
            amount(limits.wide("maximumScratchBytes")),
            amount(limits.wide("maximumCandidates")),
            amount(limits.wide("maximumWireBytes"))};
}

jlongArray groups(JNIEnv& env, Record& membership) {
    const auto array = static_cast<jlongArray>(membership.object("groups", "[J"));
    required(env, array);
    return array;
}

std::size_t countGroups(JNIEnv& env, jlongArray array) {
    const auto count = env.GetArrayLength(array);
    pending(env);
    return static_cast<std::size_t>(count);
}

struct Evaluation {
    Kind status{Kind::invalidInput};
    std::optional<rgn::FlockPreferences> preferences;
    std::size_t candidates{};
    std::uint64_t work{};
    std::size_t scratchPeak{};
};

rgn::FlockInfluence influence(JNIEnv& env, Record& settings, const char* field) {
    Record input(env, settings.object(field, "Lrgn/motion/steering/modes/Flock$Influence;"));
    return {input.number("radius"), input.number("weight")};
}

class FlockCall {
public:
    FlockCall(JNIEnv& env, const rgn::AvoidancePopulation& population, Limits limits)
        : env_(env), population_(population), limits_(limits), work_(limits.work),
          groupQuota_(limits.groupBytes, *std::pmr::new_delete_resource()),
          scratchQuota_(limits.scratchBytes, *std::pmr::new_delete_resource()),
          groups_(&groupQuota_), scratch_(&scratchQuota_) {}

    Kind capture(Record& membership, jlongArray array, std::size_t count) {
        // A IDs: O(A) time and O(A) reusable native storage. Preflight both
        // transfer caps before reading. The fixed JNI block needs O(1) stack.
        constexpr auto fixed = sizeof(rgn::MovementObservation) + sizeof(rgn::SourceRevision)
                               + sizeof(rgn::FlockMembership) + sizeof(rgn::FlockSettings)
                               + sizeof(std::size_t) + sizeof(Limits) + sizeof(rgn::FlockResult)
                               + sizeof(std::size_t);
        if (count > limits_.groupBytes / sizeof(std::uint64_t))
            return Kind::memoryLimit;
        if (count > limits_.work)
            return Kind::workLimit;
        if (limits_.wireBytes < fixed
            || count > (limits_.wireBytes - fixed) / sizeof(std::uint64_t))
            return Kind::memoryLimit;
        try {
            groups_.resize(count);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return Kind::memoryLimit;
        } catch (const std::bad_alloc&) {
            return Kind::allocationFailure;
        }
        if (!work_.consume(count))
            return Kind::workLimit;
        revision_ =
            movement::readRevision(env_, membership.object("population", "Lrgn/support/Revision;"));
        std::array<jlong, 64> block;
        for (std::size_t offset = 0; offset < count;) {
            const auto length = std::min(block.size(), count - offset);
            env_.GetLongArrayRegion(
                array, static_cast<jsize>(offset), static_cast<jsize>(length), block.data());
            pending(env_);
            for (std::size_t index = 0; index < length; ++index)
                groups_[offset + index] = std::bit_cast<std::uint64_t>(block[index]);
            offset += length;
        }
        wireBytes_ = fixed + count * sizeof(std::uint64_t);
        return Kind::ready;
    }

    Evaluation evaluate(Record& input, std::size_t index) {
        if (index >= groups_.size()
            || groups_.size() != population_.source()->observations().size())
            return {};
        const auto capacity = std::min(groups_.size() - 1, limits_.candidates);
        if (capacity > limits_.scratchBytes / sizeof(std::size_t))
            return {Kind::memoryLimit, {}};
        const auto before = work_.used();
        if (!work_.consume(capacity))
            return {Kind::workLimit, {}};
        try {
            // K scratch entries: O(K) initialization per attempt under the
            // charged grant, O(K) peak scratch shared across all requests.
            // The vector keeps capacity through the batch; no reallocation for
            // a subsequent request using the same population and limits.
            if (scratch_.empty())
                scratch_.resize(capacity);
            else
                std::ranges::fill(scratch_, 0);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return {Kind::memoryLimit, {}, 0, work_.used() - before};
        } catch (const std::bad_alloc&) {
            return {Kind::allocationFailure, {}, 0, work_.used() - before};
        }
        Record settings(env_,
                        input.object("settings", "Lrgn/motion/steering/modes/Flock$Settings;"));
        const auto result = rgn::evaluateFlock(
            population_,
            index,
            movement::readObservation(env_, input.object("observed", "Lrgn/movement/Observation;")),
            movement::readRevision(env_, input.object("frame", "Lrgn/support/Revision;")),
            {revision_, groups_},
            {influence(env_, settings, "separation"),
             influence(env_, settings, "cohesion"),
             influence(env_, settings, "alignment"),
             settings.number("separationSpeed"),
             settings.number("cohesionSpeed")},
            scratch_,
            work_);
        return {result.status,
                result.preferences,
                result.candidates,
                work_.used() - before,
                scratchQuota_.peak()};
    }

    bool hasWork() const noexcept {
        return work_.used() < work_.limit() && !work_.exhausted();
    }
    std::uint64_t work() const noexcept {
        return work_.used();
    }
    std::size_t wireBytes() const noexcept {
        return wireBytes_;
    }
    std::size_t scratchPeak() const noexcept {
        return scratchQuota_.peak();
    }

private:
    JNIEnv& env_;
    const rgn::AvoidancePopulation& population_;
    const Limits limits_;
    rgn::WorkBudget work_;
    rgn::QuotaResource groupQuota_, scratchQuota_;
    std::pmr::vector<std::uint64_t> groups_;
    std::pmr::vector<std::size_t> scratch_;
    rgn::SourceRevision revision_{};
    std::size_t wireBytes_{};
};

jobject preferencesValue(JNIEnv& env, const std::optional<rgn::FlockPreferences>& value) {
    if (!value)
        return optional(env, nullptr);
    const auto vector = [&](const std::optional<rgn::Vec3>& field) {
        return optional(env, field ? geometry::vector(env, *field) : nullptr);
    };
    return optional(
        env,
        construct(
            env,
            "rgn/motion/steering/modes/Flock$Preferences",
            "(Ljava/util/Optional;Ljava/util/Optional;Ljava/util/Optional;Ljava/util/Optional;)V",
            vector(value->separation),
            vector(value->cohesion),
            vector(value->alignment),
            vector(value->velocity)));
}

jobject evaluationValue(JNIEnv& env, const Evaluation& value) {
    return construct(env,
                     "rgn/motion/steering/modes/Flock$Evaluation",
                     "(Lrgn/support/Status;Ljava/util/Optional;JJJ)V",
                     avoidance::publicStatus(env, value.status),
                     preferencesValue(env, value.preferences),
                     static_cast<jlong>(value.candidates),
                     static_cast<jlong>(value.work),
                     static_cast<jlong>(value.scratchPeak));
}

jobject singleValue(JNIEnv& env, const Evaluation& value, const FlockCall& call) {
    return construct(env,
                     "rgn/motion/steering/modes/Flock$Outcome",
                     "(Lrgn/support/Status;Ljava/util/Optional;JJJJ)V",
                     avoidance::publicStatus(env, value.status),
                     preferencesValue(env, value.preferences),
                     static_cast<jlong>(value.candidates),
                     static_cast<jlong>(call.work()),
                     static_cast<jlong>(call.wireBytes()),
                     static_cast<jlong>(value.scratchPeak));
}

jobject batchValue(JNIEnv& env,
                   Kind kind,
                   jint unprocessed,
                   jobject entries = nullptr,
                   const FlockCall* call = nullptr) {
    const auto collections = checked(env, env.FindClass("java/util/Collections"));
    const auto wrapper =
        checked(env,
                env.GetStaticMethodID(collections,
                                      entries ? "unmodifiableList" : "emptyList",
                                      entries ? "(Ljava/util/List;)Ljava/util/List;"
                                              : "()Ljava/util/List;"));
    const auto published =
        checked(env,
                entries ? env.CallStaticObjectMethod(collections, wrapper, entries)
                        : env.CallStaticObjectMethod(collections, wrapper));
    return construct(env,
                     "rgn/motion/steering/modes/Flock$BatchOutcome",
                     "(Lrgn/support/Status;Ljava/util/List;IJJJ)V",
                     avoidance::publicStatus(env, kind),
                     published,
                     unprocessed,
                     static_cast<jlong>(call ? call->work() : 0),
                     static_cast<jlong>(call ? call->wireBytes() : 0),
                     static_cast<jlong>(call ? call->scratchPeak() : 0));
}

jobject evaluateBatch(JNIEnv& env, jobject requests, jint count, FlockCall& call) {
    const auto iterable = checked(env, env.FindClass("java/lang/Iterable"));
    const auto iteratorMethod =
        checked(env, env.GetMethodID(iterable, "iterator", "()Ljava/util/Iterator;"));
    const auto cursor = env.CallObjectMethod(requests, iteratorMethod);
    pending(env);
    const auto iterator = checked(env, env.FindClass("java/util/Iterator"));
    requireInstance(env, cursor, iterator);
    const auto next = checked(env, env.GetMethodID(iterator, "next", "()Ljava/lang/Object;"));
    const auto hasNext = checked(env, env.GetMethodID(iterator, "hasNext", "()Z"));
    const auto more = [&] {
        const auto present = env.CallBooleanMethod(cursor, hasNext);
        pending(env);
        return present;
    };
    const auto entries = construct(env, "java/util/ArrayList", "()V");
    const auto list = checked(env, env.FindClass("java/util/List"));
    const auto append = checked(env, env.GetMethodID(list, "add", "(Ljava/lang/Object;)Z"));
    const auto actor = checked(env, env.FindClass("rgn/motion/steering/modes/Flock$ActorRequest"));
    // G attempted requests: one pass over the iterator even for a linked list,
    // O(1) local references per entry and O(G) returned Java storage. Only
    // typed values survive the call. JVM callbacks/allocator costs are separate.
    jint completed{};
    auto kind = Kind::ready;
    while (completed < count && more()) {
        if (!call.hasWork()) {
            kind = Kind::workLimit;
            break;
        }
        LocalFrame frame(env, 64);
        if (!frame.valid())
            throw JavaException{};
        const auto request = env.CallObjectMethod(cursor, next);
        pending(env);
        requireInstance(env, request, actor);
        Record input(env, request);
        const auto result =
            call.evaluate(input, static_cast<std::size_t>(input.integer("actorIndex")));
        env.CallBooleanMethod(entries, append, evaluationValue(env, result));
        pending(env);
        ++completed;
        if (result.status == Kind::workLimit) {
            kind = Kind::workLimit;
            break;
        }
    }
    if (kind == Kind::ready && (completed != count || more()))
        kind = Kind::invalidInput;
    return batchValue(env, kind, count - completed, entries, &call);
}
}
}

using namespace rgn_java::jni;
using namespace rgn_java::jni::steering;

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_steering_NativePopulationGuidance_flock(
    JNIEnv* env, jclass, jobject owner, jobject request, jobject limits) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        const auto& population = avoidance::borrowPopulation(*env, owner);
        FlockCall call(*env, population, readLimits(*env, limits));
        Record input(*env, request);
        Record membership(
            *env, input.object("membership", "Lrgn/motion/steering/modes/Flock$Membership;"));
        const auto array = groups(*env, membership);
        const auto count = countGroups(*env, array);
        const auto index = static_cast<std::size_t>(input.integer("actorIndex"));
        if (index >= count)
            return singleValue(*env, {}, call);
        const auto kind = call.capture(membership, array, count);
        if (kind != Kind::ready)
            return singleValue(*env, {kind, {}}, call);
        return singleValue(*env, call.evaluate(input, index), call);
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_steering_NativePopulationGuidance_flockBatch(
    JNIEnv* env, jclass, jobject owner, jobject membership, jobject requests, jobject limits) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        const auto& population = avoidance::borrowPopulation(*env, owner);
        Record bounded(*env, limits);
        Sequence list(*env);
        const auto count = list.count(requests);
        if (count < 0)
            return batchValue(*env, Kind::invalidInput, 0);
        if (count > bounded.integer("maximumRequests"))
            return batchValue(*env, Kind::memoryLimit, count);
        if (count == 0)
            return batchValue(*env, Kind::ready, 0);
        FlockCall call(
            *env,
            population,
            readLimits(*env, bounded.object("shared", "Lrgn/motion/steering/modes/Flock$Limits;")));
        Record input(*env, membership);
        const auto array = groups(*env, input);
        const auto kind = call.capture(input, array, countGroups(*env, array));
        return kind == Kind::ready ? evaluateBatch(*env, requests, count, call)
                                   : batchValue(*env, kind, count);
    });
}
