// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "fixed_values.h"
#include "values.h"
#include "../../geometry/values.h"
#include "../../movement/values.h"
#include "../../navigation/values.h"
#include "../../support/list_cursor.h"
#include "../../support/sequence.h"
#include "../../../motion/steering/fixed_wire.h"
#include "rgn_internal_jni_motion_steering_BoundSteeringTargets.h"
#include <limits>

namespace rgn_java::jni::steering {
namespace {
using Kind = rgn::SteeringStatus;

struct Request {
    FixedAdmission admission;
    rgn::WorkBudget work;
    std::size_t conversionPeak{};

    jobject outcome(JNIEnv& env, Kind kind, jobject preference = nullptr) const {
        const auto status = kind == Kind::discontinuousTrail ? FixedStatus{"REFUSED", kind}
                                                             : fixedStatus(kind, preference);
        return fixedOutcome(env, status, preference, work.used(), admission.used(), conversionPeak);
    }
};

template <class Evaluate, class Refuse>
jobject withRequest(JNIEnv& env, jobject limits, Evaluate&& evaluate, Refuse&& refuse) {
    return invokeValue<jobject>(env, [&] {
        navigation::reserveLocals(env);
        Record bounded(env, limits);
        Request request{FixedAdmission(bounded.wide("maximumWireBytes")),
                        rgn::WorkBudget(amount(bounded.wide("work")))};
        const auto layout = rgn_java::steering::collectionTargetWireLayout();
        try {
            return evaluate(request, bounded, layout);
        } catch (const FixedWireRefusal&) {
            return refuse(request, Kind::memoryLimit);
        } catch (const Refusal& error) {
            return refuse(request, error.status);
        }
    });
}

jobject targetOutcome(JNIEnv& env,
                      Request& request,
                      Kind kind,
                      const std::optional<rgn::SteeringTargetObservation>& value) {
    const auto preference = kind == Kind::ready && value ? targetValue(env, *value) : nullptr;
    return request.outcome(env, kind, preference);
}

jobject exploration(JNIEnv& env, jobject outcome, std::uint64_t offset) {
    return construct(env,
                     "rgn/motion/steering/SteeringTargets$Exploration",
                     "(Lrgn/motion/steering/SteeringTargets$Outcome;J)V",
                     outcome,
                     std::bit_cast<jlong>(offset));
}

rgn::SteeringExplorationSample readSample(JNIEnv& env, jobject value) {
    Record input(env, value);
    return {std::bit_cast<std::uint64_t>(input.wide("seed")),
            std::bit_cast<std::uint64_t>(input.wide("offset"))};
}

template <class Evaluate>
jobject withExploration(JNIEnv& env, jobject limits, jobject sample, Evaluate&& evaluate) {
    return withRequest(
        env, limits, std::forward<Evaluate>(evaluate), [&](const Request& request, Kind reason) {
            Record input(env, sample);
            return exploration(env,
                               request.outcome(env, reason),
                               std::bit_cast<std::uint64_t>(input.wide("offset")));
        });
}

rgn::SourceRevision revision(JNIEnv& env, Record& input, const char* name) {
    return movement::readRevision(env, input.object(name, "Lrgn/support/Revision;"));
}

rgn::Vec3 vector(JNIEnv& env, Record& input, const char* name) {
    return geometry::vector(env, input.object(name, "Lrgn/geometry/Vec3;"));
}

template <class Decode, class Evaluate>
auto withCollection(JNIEnv& env,
                    jobject list,
                    Request& request,
                    Record& limits,
                    std::size_t stride,
                    Kind entryLimit,
                    const char* elementType,
                    Decode&& decode,
                    Evaluate&& evaluate) {
    const auto declared = Sequence(env).count(list);
    if (declared < 0) {
        raise(env, "java/lang/IllegalArgumentException", "Negative steering collection size");
        throw JavaException{};
    }
    const auto count = static_cast<std::size_t>(declared);
    if (count > amount(limits.wide("maximumEntries")))
        throw Refusal{entryLimit};
    if (count > request.work.limit())
        throw Refusal{Kind::workLimit};
    if (count > std::numeric_limits<std::size_t>::max() / stride)
        throw FixedWireRefusal{};
    request.admission.visit(count * stride);

    using Value = decltype(decode(static_cast<jobject>(nullptr)));
    const auto maximum = amount(limits.wide("maximumConversionBytes"));
    const bool fits = count <= maximum / sizeof(Value);
    rgn::QuotaResource quota(maximum, *std::pmr::new_delete_resource());
    std::pmr::vector<Value> converted(&quota);
    if (fits) {
        try {
            converted.reserve(count);
        } catch (const std::bad_alloc&) {
            // Preserve the producer's reads and exceptions before reporting
            // an allocation failure, as with the former two-stage transport.
        }
    }
    const bool stored = fits && converted.capacity() >= count;
    if (count) {
        // N admitted records, one traversal with at most N+1 next calls.
        // O(N) conversion time and O(N*sizeof(Value)) requested storage.
        // Over the conversion cap only a single decoded item and a bounded
        // frame are live. Iterator and JVM costs are outside these figures.
        const auto type = checked(env, env.FindClass(elementType));
        ListCursor cursor(env, list);
        std::size_t visited = 0;
        while (cursor.hasNext()) {
            LocalFrame frame(env, 16);
            checked(env, frame.valid() ? JNI_TRUE : JNI_FALSE);
            const auto item = cursor.next();
            if (visited == count)
                throw Refusal{Kind::invalidInput};
            requireInstance(env, item, type);
            auto value = decode(item);
            if (stored)
                converted.push_back(value);
            ++visited;
        }
        env.DeleteLocalRef(type);
        if (visited != count)
            throw Refusal{Kind::invalidInput};
    }
    if (!fits)
        throw Refusal{Kind::memoryLimit};
    if (!request.work.consume(count))
        throw Refusal{Kind::workLimit};
    if (!stored)
        throw Refusal{quota.exhausted() ? Kind::memoryLimit : Kind::allocationFailure};
    request.conversionPeak = quota.peak();
    return evaluate(std::span<const Value>{converted});
}

jobject trail(JNIEnv& env, jobject trail, jobject expected, jobject settings, jobject limits) {
    return withRequest(
        env,
        limits,
        [&](Request& request, Record& configured, const auto& layout) {
            request.admission.visit(layout.trail);
            Record input(env, trail);
            const auto frame = revision(env, input, "frame");
            const auto observation = revision(env, input, "observation");
            const auto epoch = readEpoch(env, expected);
            const auto speed = input.number("advanceSpeed");
            Record options(env, settings);
            const rgn::SteeringTrailSettings native{options.number("distanceBehind"),
                                                    options.number("maximumAge"),
                                                    options.number("maximumSegmentLength"),
                                                    amount(configured.wide("maximumEntries"))};
            request.admission.visit(layout.targetReport);
            const auto result = withCollection(
                env,
                input.object("samples", "Ljava/util/List;"),
                request,
                configured,
                layout.trailSample,
                Kind::trailSampleLimit,
                "rgn/motion/steering/SteeringTargets$TrailSample",
                [&](jobject item) {
                    Record sample(env, item);
                    return rgn::SteeringTrailSample{vector(env, sample, "position"),
                                                    sample.number("time")};
                },
                [&](auto samples) {
                    return rgn::resolveSteeringTrail(
                        {samples, frame, observation, speed}, epoch, native, request.work);
                });
            return targetOutcome(env, request, result.status, result.target);
        },
        [&](const Request& request, Kind reason) { return request.outcome(env, reason); });
}

jobject
region(JNIEnv& env, jobject region, jobject observedPosition, jobject expected, jobject limits) {
    return withRequest(
        env,
        limits,
        [&](Request& request, Record& configured, const auto& layout) {
            request.admission.visit(layout.region);
            Record input(env, region);
            const auto position = vector(env, input, "position");
            const auto observed = geometry::vector(env, observedPosition);
            const auto observation = revision(env, input, "observation");
            const auto epoch =
                readEpoch(env, input.object("epoch", "Lrgn/motion/steering/Steering$Epoch;"));
            const auto targetEpoch = readEpoch(env, expected);
            constexpr auto type = "rgn/motion/steering/SteeringTargets$RegionRelation";
            constexpr auto signature = "Lrgn/motion/steering/SteeringTargets$RegionRelation;";
            const auto relation =
                enumMatches(env, input.object("relation", signature), type, "INSIDE", signature)
                    ? rgn::PointRelation::inside
                    : rgn::PointRelation::outside;
            request.admission.visit(layout.targetReport);
            const auto resolve = [&](std::span<const rgn::Vec3> points) {
                return rgn::resolveSteeringRegion({position, relation, points, epoch, observation},
                                                  observed,
                                                  targetEpoch,
                                                  request.work);
            };
            const auto result = relation == rgn::PointRelation::inside
                                    ? resolve({})
                                    : withCollection(
                                          env,
                                          input.object("candidates", "Ljava/util/List;"),
                                          request,
                                          configured,
                                          layout.vector,
                                          Kind::termLimit,
                                          "rgn/geometry/Vec3",
                                          [&](jobject item) { return geometry::vector(env, item); },
                                          resolve);
            return targetOutcome(env, request, result.status, result.target);
        },
        [&](const Request& request, Kind reason) { return request.outcome(env, reason); });
}

jobject
randomPoint(JNIEnv& env, jobject destinations, jobject expected, jobject sample, jobject limits) {
    return withExploration(
        env, limits, sample, [&](Request& request, Record& configured, const auto& layout) {
            request.admission.visit(layout.destinations);
            Record input(env, destinations);
            const auto observation = revision(env, input, "observation");
            const auto epoch =
                readEpoch(env, input.object("epoch", "Lrgn/motion/steering/Steering$Epoch;"));
            const auto targetEpoch = readEpoch(env, expected);
            const auto random = readSample(env, sample);
            request.admission.visit(layout.randomPointReport);
            const auto result = withCollection(
                env,
                input.object("points", "Ljava/util/List;"),
                request,
                configured,
                layout.vector,
                Kind::termLimit,
                "rgn/geometry/Vec3",
                [&](jobject item) { return geometry::vector(env, item); },
                [&](auto points) {
                    return rgn::selectSteeringRandomPoint(
                        {points, epoch, observation}, targetEpoch, random, request.work);
                });
            const auto preference =
                result.status == Kind::ready && result.target
                    ? construct(
                          env,
                          "rgn/motion/steering/SteeringTargets$RandomPoint",
                          "(JLrgn/motion/steering/Steering$Target;)V",
                          std::bit_cast<jlong>(static_cast<std::uint64_t>(result.target->index)),
                          targetValue(env, result.target->observation))
                    : nullptr;
            return exploration(
                env, request.outcome(env, result.status, preference), result.nextOffset);
        });
}

jobject wander(
    JNIEnv& env, jobject heading, jobject plane, jobject settings, jobject sample, jobject limits) {
    return withExploration(env, limits, sample, [&](Request& request, Record&, const auto& layout) {
        request.admission.visit(layout.wander);
        const auto direction = geometry::vector(env, heading);
        std::optional<rgn::Vec3> normal;
        if (plane) {
            request.admission.visit(layout.vector);
            normal = geometry::vector(env, plane);
        }
        Record input(env, settings);
        const rgn::SteeringWanderSettings native{input.number("speed"),
                                                 input.number("maximumTurn")};
        const auto random = readSample(env, sample);
        request.admission.visit(layout.wanderReport);
        const auto result =
            rgn::proposeSteeringWander(direction, normal, native, random, request.work);
        const auto preference = result.status == Kind::ready && result.target
                                    ? construct(env,
                                                "rgn/motion/steering/Steering$Direction",
                                                "(Lrgn/geometry/Vec3;D)V",
                                                geometry::vector(env, result.target->direction),
                                                result.target->speed)
                                    : nullptr;
        return exploration(env, request.outcome(env, result.status, preference), result.nextOffset);
    });
}
} // namespace
} // namespace rgn_java::jni::steering

using namespace rgn_java::jni;

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_steering_BoundSteeringTargets_trail(
    JNIEnv* env, jclass, jobject trail, jobject expected, jobject settings, jobject limits) {
    return steering::trail(*env, trail, expected, settings, limits);
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_steering_BoundSteeringTargets_region(
    JNIEnv* env, jclass, jobject region, jobject observed, jobject expected, jobject limits) {
    return steering::region(*env, region, observed, expected, limits);
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_steering_BoundSteeringTargets_randomPoint(
    JNIEnv* env, jclass, jobject destinations, jobject expected, jobject sample, jobject limits) {
    return steering::randomPoint(*env, destinations, expected, sample, limits);
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_steering_BoundSteeringTargets_wander(JNIEnv* env,
                                                                  jclass,
                                                                  jobject heading,
                                                                  jobject plane,
                                                                  jobject settings,
                                                                  jobject sample,
                                                                  jobject limits) {
    return steering::wander(*env, heading, plane, settings, sample, limits);
}
