// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "values.h"
#include "../../support/optional_double.h"
#include "detail/guards.h"
#include "../../../motion/steering/fixed_wire.h"
#include "../../../motion/steering/standalone.h"
#include "../../geometry/values.h"
#include "../../movement/values.h"
#include "../../navigation/profile/values.h"
#include "../../navigation/values.h"
#include "../../support/sequence.h"
#include "../../support/text.h"
#include "rgn_internal_jni_motion_steering_NativeStandaloneSteering.h"
#include <cmath>

namespace rgn_java::jni::steering {
namespace {
using Kind = rgn::SteeringStatus;

struct Request {
    rgn::SourceRevision configuration;
    double interval;
    rgn::MovementState observed;
};

std::optional<Request> readRequest(JNIEnv& env, Record& input) {
    const auto interval = input.number("interval");
    const auto configuration =
        movement::readRevision(env, input.object("configuration", "Lrgn/support/Revision;"));
    if (!configuration.identity || !configuration.revision || !std::isfinite(interval)
        || interval <= 0)
        return {};
    return Request{configuration,
                   interval,
                   movement::readState(env, input.object("observed", "Lrgn/movement/State;"))};
}

rgn::SteeringEvaluation evaluate(JNIEnv& env,
                                 Record& input,
                                 const Request& request,
                                 const rgn::SteeringSettings& settings,
                                 std::span<const rgn::SteeringTerm> terms,
                                 const rgn::SteeringComposition* composition,
                                 rgn::WorkBudget& work) {
    auto epoch = input.object("epoch", "Lrgn/motion/steering/Steering$Epoch;");
    return rgn_java::steering::evaluateStandalone(settings,
                                                  request.configuration,
                                                  request.observed,
                                                  request.interval,
                                                  epoch ? std::optional{readEpoch(env, epoch)}
                                                        : std::nullopt,
                                                  terms,
                                                  composition,
                                                  work);
}

jobject report(JNIEnv& env,
               const rgn::SteeringEvaluation& value,
               std::uint64_t work,
               jlong wireBytes,
               std::size_t conversion) {
    const auto kind = value.status;
    // Preserve the vocabulary of the autonomous weighted report. The detailed
    // JNI registry also exposes statuses of unrelated strategies and callbacks.
    const bool other = kind >= Kind::missingRegionCandidate && kind != Kind::missingFieldSample;
    const bool statusOnly = kind == Kind::allocationFailure || kind == Kind::callbackFailure;
    const auto velocity = kind == Kind::ready ? value.velocity : std::nullopt;
    const auto angular = kind == Kind::ready ? value.angularVelocity : std::nullopt;
    return construct(
        env,
        "rgn/motion/steering/Steering$Report",
        "(Lrgn/support/Status;Lrgn/motion/steering/Steering$Issue;Ljava/util/Optional;Ljava/util/Optional;Ljava/util/Optional;Ljava/util/Optional;JJJJ)V",
        status(env, other ? "UNSUPPORTED" : statusName(kind)),
        other ? enumValue(env,
                          "rgn/motion/steering/Steering$Issue",
                          "OTHER",
                          "Lrgn/motion/steering/Steering$Issue;")
              : fixedIssueValue(env, statusOnly ? Kind::ready : kind),
        optional(env, velocity ? geometry::vector(env, *velocity) : nullptr),
        optional(env, angular ? geometry::vector(env, *angular) : nullptr),
        optional(env,
                 value.configuration ? movement::revision(env, *value.configuration) : nullptr),
        optional(env, value.epoch ? epochValue(env, *value.epoch) : nullptr),
        static_cast<jlong>(work),
        wireBytes,
        static_cast<jlong>(conversion),
        static_cast<jlong>(value.statistics.peakBytes));
}

std::size_t width(JNIEnv& env, jintArray widths, jsize index) {
    jint result{};
    env.GetIntArrayRegion(widths, index, 1, &result);
    pending(env);
    if (result <= 0)
        throw std::invalid_argument("Invalid admitted steering key width");
    return static_cast<std::size_t>(result);
}

rgn::SteeringEvaluation evaluateAdmitted(JNIEnv& env,
                                         Record& input,
                                         jobject settings,
                                         jobjectArray terms,
                                         jintArray widths,
                                         std::size_t keyBytes,
                                         std::size_t motionCount,
                                         std::size_t conversionBytes,
                                         rgn::WorkBudget& work,
                                         rgn::QuotaResource& conversion) {
    const auto request = readRequest(env, input);
    if (!request)
        return {Kind::invalidInput, {}};

    required(env, terms);
    required(env, widths);
    const auto count = env.GetArrayLength(terms);
    pending(env);
    const auto widthCount = env.GetArrayLength(widths);
    pending(env);
    if (count != widthCount || motionCount > static_cast<std::size_t>(count))
        throw std::invalid_argument("Invalid admitted steering term shape");
    if (!rgn_java::steering::weightedTermsFit(count, conversionBytes))
        return {Kind::memoryLimit, {}};
    if (!work.consume(count))
        return {Kind::workLimit, {}};
    std::size_t admittedKeys{};
    for (jsize index = 0; index < count; ++index) {
        const auto bytes = width(env, widths, index);
        if (bytes > keyBytes - admittedKeys)
            throw std::invalid_argument("Invalid admitted steering key storage");
        admittedKeys += bytes;
        if (!work.consume(bytes))
            return {Kind::workLimit, {}};
    }
    if (admittedKeys != keyBytes)
        throw std::invalid_argument("Invalid admitted steering key storage");
    if (!rgn_java::steering::weightedMotionsFit(count, motionCount, conversionBytes))
        return {Kind::memoryLimit, {}};

    // For N terms, M motions and K admitted UTF-8 bytes: O(N+K) time, O(N+M)
    // conversion, exactly K key payload bytes under wire admission. The kernel
    // scratch and JVM codec allocations are separate. Reserve before borrowing.
    std::vector<char> keys(keyBytes);
    std::pmr::vector<rgn::SteeringTerm> converted(&conversion);
    std::pmr::vector<rgn::SteeringTargetMotion> motions(&conversion);
    converted.reserve(count);
    motions.reserve(motionCount);
    Reader reader(env, work, conversion, 0);
    std::size_t offset{};
    for (jsize index = 0; index < count; ++index) {
        LocalFrame frame(env, 32);
        if (!frame.valid())
            throw JavaException{};
        Record row(env, checked(env, env.GetObjectArrayElement(terms, index)));
        const auto bytes = width(env, widths, index);
        auto destination = std::span(keys).subspan(offset, bytes);
        writeText(
            env, static_cast<jstring>(row.object("strategy", "Ljava/lang/String;")), destination);
        offset += bytes;
        const auto observation =
            reader.targetObservation(row.object("target", "Lrgn/motion/steering/Steering$Target;"));
        if (observation.motion) {
            if (motions.size() == motionCount)
                throw std::invalid_argument("Invalid admitted steering motion storage");
            motions.push_back(*observation.motion);
        }
        converted.push_back({{destination.data(), destination.size()},
                             observation.position,
                             row.number("weight"),
                             observation.motion ? &motions.back() : nullptr});
    }
    return evaluate(env,
                    input,
                    *request,
                    profile::readSteeringSettings(env, settings),
                    converted,
                    nullptr,
                    work);
}

rgn::SteeringEvaluation composeAdmitted(JNIEnv& env,
                                        Record& input,
                                        const Request& request,
                                        jobject settingsValue,
                                        jobject composition,
                                        std::size_t keyBytes,
                                        std::size_t maximumKey,
                                        rgn::WorkBudget& work) {
    // Six fixed axes at most, O(K) key bytes in wire storage. No native
    // term conversion or list nodes. Working views expire with this call.
    Reader::CompositionKeys keys(keyBytes, Reader::CompositionKeys::Work::admittedBytes);
    Reader reader(env, work, keys.memory, maximumKey);
    reader.limitPayloadBytes(keyBytes);
    CompositionData data;
    reader.composition(composition, data, false, &keys);
    auto settings = profile::readSteeringSettings(env, settingsValue);
    applyObservationSettings(data, settings);
    return evaluate(env, input, request, settings, {}, &data.value, work);
}

rgn::SteeringBranchSelection choose(JNIEnv& env,
                                    Record& selection,
                                    Sequence& list,
                                    jobject branches,
                                    jint count,
                                    bool guarded,
                                    const rgn::MovementState& observed,
                                    const rgn::SteeringGuardObservation& guard,
                                    std::size_t conversionBytes,
                                    rgn::WorkBudget& work,
                                    std::pmr::memory_resource& conversion) {
    if (count < 0)
        return {Kind::invalidInput, {}};
    if (guarded) {
        Record limits(env,
                      selection.object("limits", "Lrgn/motion/steering/SteeringGuard$Limits;"));
        const auto maxConditions = amount(limits.wide("maximumConditions"));
        const auto maxNodes = amount(limits.wide("maximumNodes"));
        const auto maxDepth = amount(limits.wide("maximumDepth"));
        const auto nodes = amount(selection.wide("nodes"));
        if (static_cast<std::size_t>(count) > maxConditions || nodes > maxNodes)
            return {Kind::termLimit, {}};
        if (nodes > conversionBytes / sizeof(rgn::SteeringGuardNode))
            return {Kind::memoryLimit, {}};
        if (!work.consume(nodes))
            return {Kind::workLimit, {}};
        std::pmr::vector<rgn::SteeringGuardNode> forest(&conversion);
        forest.reserve(nodes);
        for (jint index = 0; index < count; ++index) {
            LocalFrame frame(env, 32);
            if (!frame.valid())
                throw JavaException{};
            Record row(env, list.at(branches, index));
            appendGuardNodes(
                env, row.object("guard", "Lrgn/motion/steering/SteeringGuard;"), nodes, forest);
        }
        if (nodes != forest.size())
            return {Kind::invalidInput, {}};
        return rgn::selectSteeringBranch(
            {forest, maxNodes, maxDepth}, count, maxConditions, observed, work, guard);
    }
    const auto maxConditions = amount(selection.wide("maximumConditions"));
    if (static_cast<std::size_t>(count) > maxConditions)
        return {Kind::termLimit, {}};
    if (static_cast<std::size_t>(count) > conversionBytes / sizeof(rgn::SteeringCondition))
        return {Kind::memoryLimit, {}};
    if (!work.consume(count))
        return {Kind::workLimit, {}};
    std::pmr::vector<rgn::SteeringCondition> conditions(&conversion);
    conditions.reserve(count);
    for (jint index = 0; index < count; ++index) {
        LocalFrame frame(env, 32);
        if (!frame.valid())
            throw JavaException{};
        Record row(env, list.at(branches, index));
        conditions.push_back(readCondition(
            env, row.object("condition", "Lrgn/motion/steering/Steering$Condition;")));
    }
    return rgn::selectSteeringBranch(conditions, maxConditions, observed, work, guard);
}

template <class Function>
rgn::SteeringEvaluation
extendedEvaluation(JNIEnv& env, const rgn::QuotaResource* conversion, Function&& evaluate) {
    try {
        return evaluate();
    } catch (const Refusal& error) {
        return {error.status, {}};
    } catch (const TextError& error) {
        return {error.failure == TextFailure::memoryLimit ? Kind::memoryLimit : Kind::invalidInput,
                {}};
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        return {Kind::memoryLimit, {}};
    } catch (const std::bad_alloc&) {
        pending(env);
        return {conversion && conversion->exhausted() ? Kind::memoryLimit : Kind::allocationFailure,
                {}};
    }
}

jobject extendedReport(JNIEnv& env,
                       const rgn::SteeringEvaluation& value,
                       std::uint64_t work,
                       jlong wireBytes,
                       std::size_t conversion) {
    const bool ready = value.status == Kind::ready;
    return construct(env,
                     "rgn/motion/steering/Steering$ExtendedReport",
                     "(Lrgn/motion/steering/Steering$Report;ZLjava/util/OptionalDouble;)V",
                     report(env, value, work, wireBytes, conversion),
                     jboolean(ready && value.passiveTranslation),
                     optionalDouble(env, ready ? value.terminalSpeedLimit : std::nullopt));
}

jobject compositionLayout(JNIEnv& env, const rgn_java::steering::CompositionWireLayout& layout) {
    return construct(env,
                     "rgn/internal/jni/motion/steering/StandaloneComposition$Layout",
                     "(JJJJJJJJJJJJJJJJJJ)V",
                     static_cast<jlong>(layout.basic),
                     static_cast<jlong>(layout.extended),
                     static_cast<jlong>(layout.extendedReport),
                     static_cast<jlong>(layout.selectionReport),
                     static_cast<jlong>(layout.springRequest),
                     static_cast<jlong>(layout.vector),
                     static_cast<jlong>(layout.target),
                     static_cast<jlong>(layout.facing),
                     static_cast<jlong>(layout.facingObservation),
                     static_cast<jlong>(layout.displacement),
                     static_cast<jlong>(layout.planeCorrection),
                     static_cast<jlong>(layout.drive),
                     static_cast<jlong>(layout.normalVelocity),
                     static_cast<jlong>(layout.radius),
                     static_cast<jlong>(layout.ellipse),
                     static_cast<jlong>(layout.frame),
                     static_cast<jlong>(layout.lead),
                     static_cast<jlong>(layout.angular));
}
}
}

using namespace rgn_java::jni;

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_steering_NativeStandaloneSteering_wireLayout(JNIEnv* env, jclass) {
    return invokeValue<jobject>(*env, [&] {
        const auto layout = rgn_java::steering::standaloneWireLayout();
        return construct(
            *env,
            "rgn/internal/jni/motion/steering/NativeStandaloneSteering$Layout",
            "(JJJJJJJJJJLrgn/internal/jni/motion/steering/StandaloneComposition$Layout;Lrgn/internal/jni/motion/steering/NativeStandaloneSteering$SelectionLayout;)V",
            static_cast<jlong>(layout.input),
            static_cast<jlong>(layout.epoch),
            static_cast<jlong>(layout.scalar),
            static_cast<jlong>(layout.prediction),
            static_cast<jlong>(layout.range),
            static_cast<jlong>(layout.facing),
            static_cast<jlong>(layout.report),
            static_cast<jlong>(layout.term),
            static_cast<jlong>(layout.motion),
            static_cast<jlong>(layout.spring),
            steering::compositionLayout(*env, layout.composition),
            construct(*env,
                      "rgn/internal/jni/motion/steering/NativeStandaloneSteering$SelectionLayout",
                      "(JJJJ)V",
                      static_cast<jlong>(layout.selection.selection),
                      static_cast<jlong>(layout.selection.guarded),
                      static_cast<jlong>(layout.selection.condition),
                      static_cast<jlong>(layout.selection.node)));
    });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_steering_NativeStandaloneSteering_composeValue(JNIEnv* env,
                                                                            jclass,
                                                                            jobject request,
                                                                            jobject settings,
                                                                            jobject composition,
                                                                            jlong keyBytes,
                                                                            jlong wireBytes) {
    return invokeValue<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        Record input(*env, request);
        Record limits(*env, input.object("limits", "Lrgn/motion/steering/Steering$Limits;"));
        rgn::WorkBudget work(steering::amount(limits.wide("work")));
        const auto value = steering::extendedEvaluation(*env, nullptr, [&] {
            const auto source = steering::readRequest(*env, input);
            if (!source)
                return rgn::SteeringEvaluation{rgn::SteeringStatus::invalidInput, {}};
            return steering::composeAdmitted(*env,
                                             input,
                                             *source,
                                             settings,
                                             composition,
                                             steering::amount(keyBytes),
                                             steering::amount(limits.wide("maximumKeyBytes")),
                                             work);
        });
        return steering::extendedReport(*env, value, work.used(), wireBytes, 0);
    });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_steering_NativeStandaloneSteering_selectValue(JNIEnv* env,
                                                                           jclass,
                                                                           jobject request,
                                                                           jobject settings,
                                                                           jobject selection,
                                                                           jboolean guarded,
                                                                           jlong keyBytes,
                                                                           jlong wireBytes) {
    return invokeValue<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        Record input(*env, request);
        Record limits(*env, input.object("limits", "Lrgn/motion/steering/Steering$Limits;"));
        rgn::WorkBudget work(steering::amount(limits.wide("work")));
        const auto conversionBytes = steering::amount(limits.wide("maximumConversionBytes"));
        rgn::QuotaResource conversion(conversionBytes, *std::pmr::new_delete_resource());
        std::optional<std::uint64_t> branch;
        const auto value = steering::extendedEvaluation(*env, &conversion, [&] {
            const auto source = steering::readRequest(*env, input);
            if (!source)
                return rgn::SteeringEvaluation{rgn::SteeringStatus::invalidInput, {}};
            Record choices(*env, selection);
            const auto target = steering::readGuardTarget(*env, choices);
            const auto epoch =
                target ? input.object("epoch", "Lrgn/motion/steering/Steering$Epoch;") : nullptr;
            const rgn::SteeringGuardObservation guard{
                target, epoch ? std::optional{steering::readEpoch(*env, epoch)} : std::nullopt};
            const auto branches = choices.object("branches", "Ljava/util/List;");
            Sequence list(*env);
            const auto count = list.count(branches);
            const auto selected = steering::choose(*env,
                                                   choices,
                                                   list,
                                                   branches,
                                                   count,
                                                   guarded,
                                                   source->observed,
                                                   guard,
                                                   conversionBytes,
                                                   work,
                                                   conversion);
            if (!selected.branch)
                return rgn::SteeringEvaluation{selected.status, {}};
            branch = *selected.branch;
            constexpr auto shape = "Lrgn/motion/steering/Steering$ExtendedComposition;";
            const auto composition =
                *branch == static_cast<std::size_t>(count)
                    ? choices.object("fallback", shape)
                    : Record(*env, list.at(branches, static_cast<jint>(*branch)))
                          .object("composition", shape);
            return steering::composeAdmitted(*env,
                                             input,
                                             *source,
                                             settings,
                                             composition,
                                             steering::amount(keyBytes),
                                             steering::amount(limits.wide("maximumKeyBytes")),
                                             work);
        });
        return construct(
            *env,
            "rgn/motion/steering/Steering$SelectionReport",
            "(Lrgn/motion/steering/Steering$ExtendedReport;Ljava/util/OptionalLong;)V",
            steering::extendedReport(*env, value, work.used(), wireBytes, conversion.peak()),
            movement::optionalLong(*env, branch));
    });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_steering_NativeStandaloneSteering_evaluateValue(JNIEnv* env,
                                                                             jclass,
                                                                             jobject request,
                                                                             jobject settings,
                                                                             jobjectArray terms,
                                                                             jintArray widths,
                                                                             jlong keyBytes,
                                                                             jint motions,
                                                                             jlong wireBytes) {
    return invokeValue<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        Record input(*env, request);
        Record limits(*env, input.object("limits", "Lrgn/motion/steering/Steering$Limits;"));
        const auto conversionBytes = steering::amount(limits.wide("maximumConversionBytes"));
        rgn::WorkBudget work(steering::amount(limits.wide("work")));
        rgn::QuotaResource conversion(conversionBytes, *std::pmr::new_delete_resource());
        rgn::SteeringEvaluation value{rgn::SteeringStatus::invalidInput, {}};
        try {
            value = steering::evaluateAdmitted(*env,
                                               input,
                                               settings,
                                               terms,
                                               widths,
                                               steering::amount(keyBytes),
                                               steering::amount(motions),
                                               conversionBytes,
                                               work,
                                               conversion);
        } catch (const std::bad_alloc&) {
            pending(*env);
            value.status = conversion.exhausted() ? rgn::SteeringStatus::memoryLimit
                                                  : rgn::SteeringStatus::allocationFailure;
        }
        return steering::report(*env, value, work.used(), wireBytes, conversion.peak());
    });
}
