// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "geometry_provider.h"
#include "streaming.h"
#include "streaming_jobs.h"
#include "../context/source.h"
#include "../values.h"
#include "../../movement/values.h"
#include "../../support/callback_dispatch.h"
#include "../../support/list_cursor.h"
#include "../../support/sequence.h"
#include "rgn_internal_jni_navigation_regional_NativeRegionalStreaming.h"
#include <algorithm>

namespace rgn_java::jni::navigation::regional {
namespace {
using Status = rgn::SearchSourceStatus;
using Key = rgn::RegionalGeometryKey;
constexpr auto bridge = "rgn/internal/jni/navigation/regional/NativeRegionalStreaming";
constexpr auto keyType = "rgn/navigation/regional/RegionalStreaming$Key";

jobject keyValue(JNIEnv& env, const Key& key) {
    return construct(
        env,
        keyType,
        "(Lrgn/support/Revision;Lrgn/support/Revision;Lrgn/support/Revision;Lrgn/navigation/context/NavigationSourceComposition$Domain;)V",
        movement::revision(env, key.world),
        movement::revision(env, key.region),
        movement::revision(env, key.construction),
        enumValue(env,
                  "rgn/navigation/context/NavigationSourceComposition$Domain",
                  key.domain == rgn::NavigationSourceDomain::ground ? "GROUND" : "VOLUME",
                  "Lrgn/navigation/context/NavigationSourceComposition$Domain;"));
}

Key readKey(JNIEnv& env, jobject value, jclass type) {
    requireInstance(env, value, type);
    Record row(env, value);
    const auto domain = readSourceDomain(
        env, row.object("domain", "Lrgn/navigation/context/NavigationSourceComposition$Domain;"));
    if (!domain)
        throw std::invalid_argument("Invalid regional geometry domain");
    return {movement::readRevision(env, row.object("world", "Lrgn/support/Revision;")),
            movement::readRevision(env, row.object("region", "Lrgn/support/Revision;")),
            movement::readRevision(env, row.object("construction", "Lrgn/support/Revision;")),
            *domain};
}

jlong available(const rgn::WorkBudget& work) noexcept {
    return static_cast<jlong>(work.limit() - work.used());
}

Status debitReply(JNIEnv& env, Record& reply, rgn::WorkBudget& work) {
    const auto credits = reply.wide("work");
    if (credits < 0)
        return Status::invalid;
    if (!work.consume(static_cast<std::uint64_t>(credits)))
        return Status::workLimit;
    return readAvailability(
        env, reply.object("status", "Lrgn/navigation/search/SearchSpace$Availability;"));
}

class Revisions final : public rgn::RegionalGeometryRevisionView {
public:
    Revisions(JNIEnv& env, jobject view)
        : dispatch_(env,
                    view,
                    "rgn/internal/jni/navigation/regional/NativeRegionalStreaming$Callbacks",
                    32),
          inspect_(dispatch_.method(
              env,
              "revision",
              "(Lrgn/navigation/regional/RegionalStreaming$RevisionView;Lrgn/navigation/regional/RegionalStreaming$Key;J)Lrgn/internal/jni/navigation/regional/NativeRegionalStreaming$RevisionReply;")) {
    }

    rgn::RegionalGeometryFreshness inspect(const Key& key,
                                           rgn::WorkBudget& work) noexcept override {
        return dispatch_.call(
            rgn::RegionalGeometryFreshness{Status::callbackFailure},
            [&](JNIEnv& env, jclass type, jobject view) -> rgn::RegionalGeometryFreshness {
                const auto requested = keyValue(env, key);
                const auto value = checked(
                    env,
                    env.CallStaticObjectMethod(type, inspect_, view, requested, available(work)));
                Record reply(env, value);
                const auto status = debitReply(env, reply, work);
                const auto changed =
                    optionalValue(env, reply.object("changedFrame", "Ljava/util/Optional;"));
                if (status != Status::ready || !changed)
                    return {status, {}};
                const auto boxed = checked(env, env.FindClass("java/lang/Long"));
                requireInstance(env, changed, boxed);
                const auto read = checked(env, env.GetMethodID(boxed, "longValue", "()J"));
                const auto number = env.CallLongMethod(changed, read);
                pending(env);
                if (number < 0)
                    return {Status::invalid, {}};
                return {status, static_cast<std::uint64_t>(number)};
            });
    }

private:
    CallbackDispatch dispatch_;
    jmethodID inspect_;
};

class SnapshotBuilder final : public rgn::RegionalGeometryBuilder {
public:
    SnapshotBuilder(JNIEnv& env, jobject builder)
        : type_(dispatchClass(env, bridge)), builder_(env, builder),
          load_(checked(
              env,
              env.GetStaticMethodID(
                  static_cast<jclass>(type_.get()),
                  "geometry",
                  "(Lrgn/navigation/regional/RegionalStreaming$Builder;Lrgn/navigation/regional/RegionalStreaming$Key;JJ)Lrgn/internal/jni/navigation/regional/NativeRegionalStreaming$GeometryReply;"))) {
    }

    rgn::RegionalGeometryProduct build(const Key& key,
                                       rgn::RegionalGeometryReservation reservation,
                                       rgn::WorkBudget& work,
                                       std::pmr::memory_resource& memory) override {
        auto* call = Call::current();
        if (!call || call->failed())
            return {Status::callbackFailure, {}};
        auto& env = call->environment();
        LocalFrame frame(env, 64);
        if (!frame.valid()) {
            call->capture(frame);
            return {Status::callbackFailure, {}};
        }
        try {
            const auto requested = keyValue(env, key);
            const auto result = checked(
                env,
                env.CallStaticObjectMethod(static_cast<jclass>(type_.get()),
                                           load_,
                                           builder_.get(),
                                           requested,
                                           static_cast<jlong>(reservation.maximumResourceBytes),
                                           available(work)));
            rgn::RegionalGeometryProduct product{Status::invalid, {}};
            {
                Record reply(env, result);
                product.status = debitReply(env, reply, work);
                if (product.status == Status::ready)
                    product = buildStreamingGeometry(
                        env,
                        reply.object("geometry",
                                     "Lrgn/navigation/regional/RegionalStreaming$Geometry;"),
                        key,
                        reservation,
                        work,
                        memory);
            }
            call->capture(frame);
            return call->failed() ? rgn::RegionalGeometryProduct{Status::callbackFailure, {}}
                                  : std::move(product);
        } catch (...) {
            call->capture(frame);
            throw;
        }
    }

private:
    const GlobalReference type_, builder_;
    const jmethodID load_;
};

struct Capacity {
    std::size_t entries, observations, frameKeys, residentBytes, controlBytes;
};

// R observation slots and K corridor keys. Decode linearly under the
// owner's grant, with one bounded local frame at a time. Both tables
// reserve O(R+K) once. Spans stay valid through the native advance.
class Observations {
public:
    Observations(Capacity cap, std::size_t lookahead, std::pmr::memory_resource& memory)
        : observations_(&memory), keys_(&memory), maximumObservations_(cap.observations),
          maximumKeys_(cap.frameKeys), lookahead_(lookahead) {
        observations_.reserve(maximumObservations_);
        keys_.reserve(maximumKeys_);
    }
    Status decode(JNIEnv& env, jobject rows, rgn::WorkBudget& work) {
        observations_.clear();
        keys_.clear();
        Sequence sequence(env);
        const auto count = sequence.count(rows);
        if (count < 0)
            return Status::invalid;
        if (static_cast<std::size_t>(count) > maximumObservations_)
            return Status::memoryLimit;
        const auto keyClass = checked(env, env.FindClass(keyType));
        const auto observationClass =
            checked(env, env.FindClass("rgn/navigation/regional/RegionalStreaming$Observation"));
        ListCursor cursor(env, rows);
        for (jint index = 0; index < count; ++index) {
            if (!work.consume(1))
                return Status::workLimit;
            if (!cursor.hasNext())
                return Status::invalid;
            LocalFrame frame(env, 32);
            checked(env, frame.valid());
            const auto value = cursor.next();
            requireInstance(env, value, observationClass);
            Record row(env, value);
            std::optional<Key> awaited;
            if (const auto field =
                    optionalValue(env, row.object("awaited", "Ljava/util/Optional;"))) {
                if (!work.consume(1))
                    return Status::workLimit;
                awaited = readKey(env, field, keyClass);
            }
            const auto corridor = row.object("corridor", "Ljava/util/List;");
            const auto hints = sequence.count(corridor);
            if (hints < 0)
                return Status::invalid;
            const auto length = std::min(lookahead_, static_cast<std::size_t>(hints));
            const auto start = keys_.size();
            if (length > maximumKeys_ - start)
                return Status::memoryLimit;
            if (length != 0) {
                ListCursor hint(env, corridor);
                for (std::size_t offset = 0; offset < length; ++offset) {
                    if (!work.consume(1))
                        return Status::workLimit;
                    if (!hint.hasNext())
                        return Status::invalid;
                    LocalFrame keyFrame(env, 24);
                    checked(env, keyFrame.valid());
                    keys_.push_back(readKey(env, hint.next(), keyClass));
                }
            }
            observations_.push_back({awaited, std::span(keys_).subspan(start, length)});
        }
        return cursor.hasNext() ? Status::invalid : Status::ready;
    }
    std::span<const rgn::RegionalStreamingObservation> values() const noexcept {
        return observations_;
    }

private:
    std::pmr::vector<rgn::RegionalStreamingObservation> observations_;
    std::pmr::vector<Key> keys_;
    std::size_t maximumObservations_, maximumKeys_, lookahead_;
};

struct Peer {
    Peer(JNIEnv& env,
         jobject view,
         jobject builder,
         Capacity cap,
         rgn::RegionalStreamingLimits limits)
        : controls(cap.controlBytes, *std::pmr::new_delete_resource()), revisions(env, view),
          cache(std::make_shared<rgn::QuotaResource>(cap.residentBytes,
                                                     *std::pmr::new_delete_resource()),
                cap.entries,
                revisions),
          jobs(limits.maximumInFlight, controls),
          stream(cache, jobs, std::make_shared<SnapshotBuilder>(env, builder), limits, controls),
          observations(cap, limits.corridorLookahead, controls) {}

    rgn::QuotaResource controls;
    Revisions revisions;
    rgn::RegionalGeometryCache cache;
    StreamingJobs jobs;
    rgn::RegionalGeometryStreaming stream;
    Observations observations;
};

Peer& peer(jlong address) {
    return *reinterpret_cast<Peer*>(static_cast<std::uintptr_t>(address));
}

jobject project(JNIEnv& env,
                const rgn::RegionalStreamingFrame& frame,
                const Peer& owner,
                const rgn::WorkBudget& work) {
    const auto counts = construct(env,
                                  "rgn/navigation/regional/RegionalStreaming$Progress",
                                  "(JJJJJJJJJJZZZZ)V",
                                  static_cast<jlong>(frame.requests),
                                  static_cast<jlong>(frame.coalesced),
                                  static_cast<jlong>(frame.resident),
                                  static_cast<jlong>(frame.inFlight),
                                  static_cast<jlong>(frame.submitted),
                                  static_cast<jlong>(frame.published),
                                  static_cast<jlong>(frame.discarded),
                                  static_cast<jlong>(frame.stale),
                                  static_cast<jlong>(frame.unavailable),
                                  static_cast<jlong>(frame.stabilizing),
                                  static_cast<jboolean>(frame.requestLimit),
                                  static_cast<jboolean>(frame.inFlightLimit),
                                  static_cast<jboolean>(frame.executorBusy),
                                  static_cast<jboolean>(frame.prefetchPressure));
    const auto held = owner.cache.residence();
    const auto residence = construct(env,
                                     "rgn/navigation/regional/RegionalStreaming$Residence",
                                     "(JJJJ)V",
                                     static_cast<jlong>(held.residentBytes),
                                     static_cast<jlong>(held.peakBytes),
                                     static_cast<jlong>(held.reservedBytes),
                                     static_cast<jlong>(owner.controls.resident()));
    const auto status = statusValue(env,
                                    rgn::NavigationProblem{frame.status == Status::ready
                                                               ? rgn::NavigationIssue::none
                                                               : rgn::NavigationIssue::source,
                                                           frame.status});
    const auto key = frame.refusedKey ? keyValue(env, *frame.refusedKey) : nullptr;
    return construct(
        env,
        "rgn/navigation/regional/RegionalStreaming$Frame",
        "(Lrgn/support/Status;Ljava/util/Optional;JLrgn/navigation/regional/RegionalStreaming$Progress;Lrgn/navigation/regional/RegionalStreaming$Residence;)V",
        status,
        optional(env, key),
        static_cast<jlong>(work.used()),
        counts,
        residence);
}
} // namespace

rgn::RegionalGeometryAcquisition lookupStreamingGeometry(JNIEnv& env,
                                                         jobject owner,
                                                         jobject value,
                                                         rgn::SourceRevision requested,
                                                         rgn::SourceRevision world,
                                                         rgn::NavigationSourceDomain domain,
                                                         rgn::WorkBudget& work) {
    if (!work.consume(1))
        return {Status::workLimit, {}};
    const auto type = checked(env, env.FindClass(keyType));
    const auto key = readKey(env, value, type);
    env.DeleteLocalRef(type);
    if (key.region != requested || key.world != world)
        return {Status::stale, {}};
    if (key.domain != domain)
        return {Status::invalid, {}};
    return readPeer<Peer>(env, owner, bridge).cache.lookup(key, work);
}

} // namespace rgn_java::jni::navigation::regional

using namespace rgn_java::jni;
using namespace rgn_java::jni::navigation;
using namespace rgn_java::jni::navigation::regional;

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_regional_NativeRegionalStreaming_openValue(
    JNIEnv* env, jclass, jobject input, jobject revisions, jobject builder) {
    return invoke<jobject>(*env, [&]() -> jobject {
        Record limits(*env, input);
        Record cap(
            *env,
            limits.object("capacity", "Lrgn/navigation/regional/RegionalStreaming$Capacity;"));
        const Capacity capacity{size(cap.integer("entries")),
                                size(cap.integer("observations")),
                                size(cap.integer("frameKeys")),
                                size(cap.wide("residentBytes")),
                                size(cap.wide("controlBytes"))};
        const rgn::RegionalStreamingLimits bounds{
            size(cap.integer("requests")),
            size(cap.integer("inFlight")),
            size(cap.integer("corridorLookahead")),
            {size(limits.wide("resourceBytesPerJob")), size(limits.wide("externalBytesPerJob"))},
            static_cast<std::uint64_t>(size(limits.wide("constructionWork"))),
            static_cast<std::uint64_t>(size(limits.wide("minimumStableFrames")))};
        try {
            auto owner = std::make_unique<Peer>(*env, revisions, builder, capacity, bounds);
            return publishPeer(*env, std::move(owner), [&](jlong address) {
                return construct(*env, bridge, "(J)V", address);
            });
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            raise(*env,
                  "java/lang/IllegalArgumentException",
                  "Streaming fixed storage exceeds its limits");
            return nullptr;
        }
    });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_regional_NativeRegionalStreaming_advanceValue(
    JNIEnv* env, jclass, jlong address, jobject rows, jobject input) {
    return invoke<jobject>(*env, [&] {
        auto& owner = peer(address);
        Record limits(*env, input);
        rgn::WorkBudget work(size(limits.wide("work")));
        const rgn::RegionalStreamingFrameLimits frameLimits{
            size(limits.integer("submissions")),
            size(limits.integer("completions")),
            static_cast<std::uint64_t>(size(limits.wide("number")))};
        const auto decoded = owner.observations.decode(*env, rows, work);
        const auto frame =
            decoded == Status::ready
                ? owner.stream.advance(owner.observations.values(), frameLimits, work)
                : rgn::RegionalStreamingFrame{decoded};
        return project(*env, frame, owner, work);
    });
}

JNIEXPORT jboolean JNICALL
Java_rgn_internal_jni_navigation_regional_NativeRegionalStreaming_runOneValue(JNIEnv* env,
                                                                              jclass,
                                                                              jlong address) {
    return invoke<jboolean>(*env,
                            [&] { return static_cast<jboolean>(peer(address).jobs.runOne()); });
}

JNIEXPORT void JNICALL
Java_rgn_internal_jni_navigation_regional_NativeRegionalStreaming_destroyValue(JNIEnv* env,
                                                                               jclass,
                                                                               jlong address,
                                                                               jobject owner) {
    static_cast<void>(invoke<bool>(*env, [&] {
        // Establish the ordinary JNI owner guard before waiting for the
        // worker loans. A reentrant close is refused before touching the gate.
        const auto type = checked(*env, env->GetObjectClass(owner));
        const auto retire = checked(*env, env->GetMethodID(type, "retireWorkers", "()V"));
        env->CallVoidMethod(owner, retire);
        pending(*env);
        delete &peer(address);
        return true;
    }));
}
