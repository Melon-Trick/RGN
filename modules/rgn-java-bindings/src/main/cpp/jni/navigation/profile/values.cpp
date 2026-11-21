// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "values.h"
#include "../../support/sequence.h"
#include "../../geometry/values.h"
#include "../../movement/values.h"
#include "../../movement/model.h"
#include "../../motion/steering/choice.h"
#include <limits>
#include <algorithm>
#include <span>
#include "../../../motion/smoothing/keys.h"
#include <rgn/planning/search_registry.h>
#include <type_traits>

namespace rgn_java::jni::profile {
namespace {
constexpr auto partialModeClass = "rgn/navigation/configuration/PartialRoutePolicy$Mode";
constexpr auto partialModeType = "Lrgn/navigation/configuration/PartialRoutePolicy$Mode;";
constexpr std::array partialModes{"DISABLED", "DISCONNECTED", "MISSING_DATA", "EITHER"};

rgn::NavigationPartialSettings partialRoute(JNIEnv& env, jobject source) {
    Record value(env, source);
    const auto mode = value.object("mode", partialModeType);
    for (std::size_t index = 0; index < partialModes.size(); ++index)
        if (enumMatches(env, mode, partialModeClass, partialModes[index], partialModeType)) {
            const auto model = optionalValue(env, value.object("hold", "Ljava/util/Optional;"));
            // O(1) fixed control and shared model; no copy of model data or JNI global reference.
            auto hold = model ? readPeer<movement::ModelPeer>(
                                    env, model, "rgn/internal/jni/movement/NativeModel")
                                    .model
                              : nullptr;
            return {static_cast<rgn::NavigationPartialMode>(index),
                    std::move(hold),
                    value.number("holdDuration"),
                    value.number("minimumProgress")};
        }
    throw Refusal{Issue::invalidSettings};
}
}
jobject partialRouteValue(JNIEnv& env, const rgn::NavigationPartialSettings& value) {
    return construct(
        env,
        "rgn/navigation/configuration/PartialRoutePolicy$Selection",
        "(Lrgn/navigation/configuration/PartialRoutePolicy$Mode;Ljava/util/Optional;DD)V",
        enumValue(env,
                  partialModeClass,
                  partialModes.at(static_cast<std::size_t>(value.mode)),
                  partialModeType),
        optional(env, value.hold ? movement::revision(env, value.hold->revision()) : nullptr),
        value.holdDuration,
        value.minimumProgress);
}
void require(bool accepted, Issue issue) {
    if (!accepted)
        throw Refusal{issue};
}
std::size_t size(jlong value) {
    require(value >= 0
            && static_cast<std::uint64_t>(value) <= std::numeric_limits<std::size_t>::max());
    return static_cast<std::size_t>(value);
}
void charge(rgn::WorkBudget& work, std::size_t amount) {
    require(work.consume(amount), Issue::workLimit);
}
namespace {
std::size_t amount(Record& input, const char* name) {
    return size(input.wide(name));
}
jobject option(JNIEnv& env, Record& input, const char* name) {
    return optionalValue(env, input.object(name, "Ljava/util/Optional;"));
}
template <class T>
std::optional<T> optionalPrimitive(
    JNIEnv& env, jobject source, const char* type, const char* method, const char* signature) {
    required(env, source);
    const auto clazz = checked(env, env.FindClass(type));
    const auto present = checked(env, env.GetMethodID(clazz, "isPresent", "()Z"));
    const auto has = env.CallBooleanMethod(source, present);
    pending(env);
    std::optional<T> result;
    if (has) {
        const auto getter = checked(env, env.GetMethodID(clazz, method, signature));
        if constexpr (std::is_same_v<T, double>)
            result = env.CallDoubleMethod(source, getter);
        else
            result = env.CallLongMethod(source, getter);
        pending(env);
    }
    env.DeleteLocalRef(clazz);
    return result;
}
std::optional<double> optionalNumber(JNIEnv& env, Record& input, const char* name) {
    return optionalPrimitive<double>(env,
                                     input.object(name, "Ljava/util/OptionalDouble;"),
                                     "java/util/OptionalDouble",
                                     "getAsDouble",
                                     "()D");
}
rgn::SearchLimits search(JNIEnv& env, jobject source) {
    Record v(env, source);
    return {amount(v, "states"), amount(v, "queueEntries"), amount(v, "bytes")};
}
rgn::MovementChecks checks(JNIEnv& env, jobject source) {
    Record v(env, source);
    return {amount(v, "bytes"), v.number("positionError"), v.number("velocityError")};
}
rgn::MovementSequenceLimits sequence(JNIEnv& env, jobject source) {
    Record v(env, source);
    return {amount(v, "phases"), amount(v, "scratchBytes"), amount(v, "bytes")};
}
rgn::RecoveryContinuation continuation(JNIEnv& env, jobject source) {
    constexpr std::array pairs{
        std::pair{"STOP", rgn::RecoveryContinuation::stop},
        std::pair{"REPLAN", rgn::RecoveryContinuation::replan},
        std::pair{"WAIT_FOR_OBSERVATION", rgn::RecoveryContinuation::waitForObservation}};
    for (const auto& value : pairs)
        if (enumMatches(env,
                        source,
                        "rgn/navigation/execution/NavigationRecovery$Continuation",
                        value.first,
                        "Lrgn/navigation/execution/NavigationRecovery$Continuation;"))
            return value.second;
    throw Refusal{Issue::invalidSettings};
}
rgn::MovementExecutionSettings execution(JNIEnv& env, jobject source) {
    Record v(env, source);
    rgn::MovementExecutionSettings result{v.number("positionError"),
                                          v.number("velocityError"),
                                          v.number("timeError"),
                                          v.number("maximumStep"),
                                          amount(v, "samplingBytes")};
    if (auto value = option(env, v, "recovery")) {
        Record recovery(env, value);
        std::optional<rgn::RecoveryDeviationLimits> rejoin;
        if (auto limit = option(env, recovery, "rejoin")) {
            Record caps(env, limit);
            rejoin = rgn::RecoveryDeviationLimits{caps.number("maximumPositionError"),
                                                  caps.number("maximumVelocityError")};
        }
        result.recovery = rgn::NavigationRecoverySettings{
            rejoin,
            continuation(
                env,
                recovery.object("afterDeviation",
                                "Lrgn/navigation/execution/NavigationRecovery$Continuation;")),
            continuation(
                env,
                recovery.object("afterStaleInput",
                                "Lrgn/navigation/execution/NavigationRecovery$Continuation;")),
            recovery.flag("rejoinDuringPhase")};
    }
    return result;
}
rgn::NavigationIncrementalResources incremental(JNIEnv& env, jobject source) {
    Record v(env, source);
    return {amount(v, "scratchBytes"), amount(v, "changedStates")};
}
rgn::SteeringSettings steeringSettings(JNIEnv& env, jobject source) {
    Record row(env, source);
    Record v(env, row.object("settings", "Lrgn/motion/steering/Steering$Settings;"));
    rgn::SteeringSettings result{v.number("maximumSpeed"),
                                 v.number("maximumAcceleration"),
                                 v.number("arrivalRadius"),
                                 v.number("slowingRadius"),
                                 amount(row, "maximumTerms"),
                                 amount(row, "scratchBytes")};
    if (auto number = optionalNumber(env, v, "fleeDistance"))
        result.flee = rgn::FleeSettings{*number};
    if (auto value = v.object("prediction", "Lrgn/motion/steering/Steering$PredictionSettings;")) {
        Record input(env, value);
        result.prediction = rgn::SteeringPredictionSettings{
            input.number("maximumTime"), optionalNumber(env, input, "maximumAcceleration")};
    }
    if (auto value = v.object("range", "Lrgn/motion/steering/Steering$RangeSettings;")) {
        Record input(env, value);
        result.range = rgn::SteeringRangeSettings{input.number("minimumDistance"),
                                                  input.number("preferredDistance"),
                                                  input.number("maximumDistance"),
                                                  input.number("responseTime")};
    }
    if (auto number = optionalNumber(env, v, "tangentialSpeed"))
        result.tangential = rgn::SteeringTangentialSettings{*number};
    if (auto value = v.object("facing", "Lrgn/motion/steering/Steering$FacingSettings;")) {
        Record input(env, value);
        result.facing = rgn::SteeringFacingSettings{input.number("responseTime"),
                                                    input.number("maximumSpeed"),
                                                    input.number("maximumAcceleration")};
    }
    Record composition(
        env, row.object("composition", "Lrgn/motion/steering/Steering$CompositionSettings;"));
    if (auto value = optionalNumber(env, composition, "planeResponseTime"))
        result.plane = rgn::SteeringPlaneSettings{*value};
    result.rendezvousResponseTime = optionalNumber(env, composition, "rendezvousResponseTime");
    if (auto value = option(env, row, "spring")) {
        Record input(env, value);
        result.spring =
            rgn::SteeringSpringSettings{input.number("stiffness"),
                                        input.number("damping"),
                                        input.number("maximumInterval"),
                                        optionalNumber(env, input, "preferredDistance")};
    }
    return result;
}
rgn::AvoidancePhaseSettings avoidance(JNIEnv& env, jobject source) {
    Record row(env, source);
    Record v(env, row.object("settings", "Lrgn/motion/following/OrientedFollowing$Avoidance;"));
    auto subdivisions = v.integer("maximumSubdivision");
    require(subdivisions >= 0);
    return {movement::readRevision(env, row.object("frame", "Lrgn/support/Revision;")),
            v.number("trackingError"),
            amount(v, "maximumNeighbors"),
            static_cast<unsigned>(subdivisions)};
}
rgn::NavigationRoutingDomains domains(JNIEnv& env, jobject source) {
    constexpr std::array values{
        std::pair{"GROUND", rgn::NavigationRoutingDomains::ground},
        std::pair{"VOLUME", rgn::NavigationRoutingDomains::volume},
        std::pair{"GROUND_AND_VOLUME", rgn::NavigationRoutingDomains::groundAndVolume}};
    for (const auto& value : values)
        if (enumMatches(env,
                        source,
                        "rgn/internal/jni/navigation/profile/NativeProfile$Domains",
                        value.first,
                        "Lrgn/internal/jni/navigation/profile/NativeProfile$Domains;"))
            return value.second;
    throw Refusal{Issue::invalidSettings};
}
rgn::SteeringChoice choice(JNIEnv& env, jobject value, std::optional<std::size_t> maximumKey) {
    const auto& source =
        readPeer<steering::ChoicePeer>(env, value, "rgn/internal/jni/motion/steering/NativeChoice")
            .value;
    require(!maximumKey || rgn::steeringKeysFit(source, *maximumKey), Issue::memoryLimit);
    return source;
}
}
rgn::SteeringSettings readSteeringSettings(JNIEnv& env, jobject source) {
    return steeringSettings(env, source);
}
rgn::NavigationOverridePolicy policy(JNIEnv& env, jobject source) {
    Record v(env, source);
    return {v.flag("strategy"),
            v.flag("search"),
            v.flag("checks"),
            v.flag("sequence"),
            v.flag("execution"),
            v.flag("path"),
            v.flag("incremental"),
            v.flag("steering"),
            v.flag("smoothing"),
            v.flag("following"),
            v.flag("steeringAvoidance"),
            v.flag("steeringChoice"),
            v.flag("routePreference"),
            v.flag("partialRoute")};
}
rgn::NavigationResolutionLimits resolution(JNIEnv& env, jobject source) {
    Record v(env, source);
    return {amount(v, "maximumKeyBytes"),
            {amount(v, "maximumMovementEntries"),
             amount(v, "maximumMovementKeyBytes"),
             amount(v, "maximumDurations"),
             amount(v, "maximumMovementBytes")},
            amount(v, "maximumFollowingCandidates"),
            amount(v, "maximumFollowingBytes")};
}
ValuesReader::ValuesReader(JNIEnv& env,
                           rgn::WorkBudget& work,
                           std::pmr::memory_resource& memory,
                           ConversionCaps& caps,
                           std::optional<std::size_t> maximumKey)
    : env_(env), work_(work), memory_(memory), caps_(caps), maximumKey_(maximumKey),
      weights_(&memory), axes_{std::pmr::vector<char>(&memory),
                               std::pmr::vector<char>(&memory),
                               std::pmr::vector<char>(&memory)} {}
std::string ValuesReader::key(jobject source, std::optional<std::size_t> localBytes) {
    const auto maximum = std::min(localBytes ? std::min(caps_.keys, *localBytes) : caps_.keys,
                                  maximumKey_.value_or(caps_.keys));
    auto bytes = readText(env_, static_cast<jstring>(source), maximum, &work_, memory_);
    caps_.keys -= bytes.size();
    return std::string(bytes.begin(), bytes.end());
}
std::string ValuesReader::algorithm(jobject source,
                                    AlgorithmRole role,
                                    std::optional<std::size_t> localBytes,
                                    bool allowIncremental) {
    required(env_, source);
    const auto expected = checked(env_, env_.FindClass("rgn/internal/navigation/AlgorithmKey"));
    const bool selectedType = env_.IsInstanceOf(source, expected);
    env_.DeleteLocalRef(expected);
    if (!selectedType) {
        raise(env_, "java/lang/ClassCastException", "AlgorithmKey required");
        throw JavaException{};
    }
    Record selection(env_, source);
    const auto literal = selection.object("literal", "Ljava/lang/String;");
    const auto builtin = selection.object("builtin", "Ljava/lang/Enum;");
    require(bool(literal) != bool(builtin));
    if (literal)
        return key(literal, localBytes);
    if (role == AlgorithmRole::search && allowIncremental) {
        const auto type =
            checked(env_, env_.FindClass("rgn/navigation/search/IncrementalStrategy"));
        if (env_.IsInstanceOf(builtin, type))
            role = AlgorithmRole::repair;
        env_.DeleteLocalRef(type);
    }
    static constexpr std::array searchKeys{std::pair{"A_STAR", rgn::searchAlgorithms::aStar},
                                           std::pair{"DIJKSTRA", rgn::searchAlgorithms::dijkstra}};
    static constexpr std::array repairKeys{
        std::pair{"LPA_STAR", rgn::searchAlgorithms::lpaStar},
        std::pair{"D_STAR_LITE", rgn::searchAlgorithms::dStarLite},
        std::pair{"D_STAR", rgn::searchAlgorithms::dStar}};
    static constexpr std::array smoothingKeys{
        std::pair{"GREEDY_SHORTCUT", rgn::smoothingAlgorithms::greedyShortcut},
        std::pair{"CATMULL_ROM", rgn::smoothingAlgorithms::catmullRom},
        std::pair{"GRADIENT_DESCENT", rgn::smoothingAlgorithms::gradientDescent},
        std::pair{"HOST", rgn_java::hostSmoothingKey},
        std::pair{"NATURAL_CUBIC", rgn::smoothingAlgorithms::naturalCubic},
        std::pair{"CUBIC_B_SPLINE", rgn::smoothingAlgorithms::cubicBSpline},
        std::pair{"ADAPTIVE_OPTIMAL", rgn::smoothingAlgorithms::adaptiveOptimal},
        std::pair{"ADAPTIVE_COMFORT", rgn::smoothingAlgorithms::adaptiveComfort},
        std::pair{"ADAPTIVE_BALANCED", rgn::smoothingAlgorithms::adaptiveBalanced},
        std::pair{"GROUND_FUNNEL", rgn::smoothingAlgorithms::groundFunnel}};
    const char* typeName = nullptr;
    const char* signature = nullptr;
    std::span<const std::pair<const char*, std::string_view>> values;
    switch (role) {
        case AlgorithmRole::search:
            typeName = "rgn/navigation/search/SearchStrategy";
            signature = "Lrgn/navigation/search/SearchStrategy;";
            values = searchKeys;
            break;
        case AlgorithmRole::repair:
            typeName = "rgn/navigation/search/IncrementalStrategy";
            signature = "Lrgn/navigation/search/IncrementalStrategy;";
            values = repairKeys;
            break;
        case AlgorithmRole::smoothing:
            typeName = "rgn/motion/smoothing/PlanSmoothing$Strategy";
            signature = "Lrgn/motion/smoothing/PlanSmoothing$Strategy;";
            values = smoothingKeys;
            break;
    }
    require(typeName && signature);
    const auto type = checked(env_, env_.FindClass(typeName));
    const bool matches = env_.IsInstanceOf(builtin, type);
    env_.DeleteLocalRef(type);
    require(matches);
    std::string_view nativeKey;
    for (const auto& [name, value] : values)
        if (enumMatches(env_, builtin, typeName, name, signature)) {
            nativeKey = value;
            break;
        }
    require(!nativeKey.empty());
    require(nativeKey.size() <= caps_.keys && (!localBytes || nativeKey.size() <= *localBytes)
                && (!maximumKey_ || nativeKey.size() <= *maximumKey_),
            Issue::keyLimit);
    // Fixed family tables: O(1) retained controls, no per-call
    // table storage/allocation. Closed lookup: O(1), then O(K) value copy for
    // K key characters. One aggregate cap/grant across all layers and repairs.
    // No Java UTF-8/PMR buffer for a builtin. Standard C++ value/JVM/allocator
    // storage remains outside conversion PMR metrics, as for literal results.
    charge(work_, nativeKey.size());
    caps_.keys -= nativeKey.size();
    return std::string(nativeKey);
}
rgn::SmoothingSettings ValuesReader::smoothing(jobject source) {
    Record declaration(env_, source);
    Record parameters(
        env_, declaration.object("parameters", "Lrgn/motion/smoothing/PlanSmoothing$Parameters;"));
    Record limits(env_, parameters.object("limits", "Lrgn/motion/smoothing/PlanSmoothing$Limits;"));
    rgn::SmoothingSettings result{};
    result.maximumAttempts = amount(limits, "maximumAttempts");
    result.maximumSpan = amount(limits, "maximumSpan");
    result.maximumModels = amount(limits, "maximumModels");
    result.maximumFixedJunctions = amount(limits, "maximumFixedJunctions");
    result.maximumScratchBytes = amount(limits, "maximumScratchBytes");
    result.maximumOutputBytes = amount(limits, "maximumOutputBytes");
    result.maximumPasses = amount(limits, "maximumPasses");
    auto strategies = declaration.object("strategies", "Ljava/util/List;");
    Sequence list(env_);
    const auto count = list.count(strategies);
    require(count >= 0);
    const auto passes = static_cast<std::size_t>(count);
    const auto localBytes = amount(limits, "maximumConfigurationBytes");
    require(passes <= caps_.passes && passes <= result.maximumPasses, Issue::collectionLimit);
    // P input key views/K bytes: O(1) overflow-safe descriptor preflight before
    // O(P+K) traversal/value copy. Local descriptor+key cap and shared key/pass
    // caps apply BEFORE reserve/copy; no reset of work or other layer credits.
    // Retained value strings/records, VM and allocator costs are not PMR scratch.
    require(passes <= localBytes / sizeof(std::string_view), Issue::memoryLimit);
    auto remaining = localBytes - passes * sizeof(std::string_view);
    caps_.passes -= passes;
    charge(work_, passes);
    result.chain.reserve(passes);
    for (jint index = 0; index < count; ++index) {
        LocalFrame frame(env_, 32);
        if (!frame.valid()) {
            Call::current()->capture(frame);
            throw JavaException{};
        }
        try {
            auto value = algorithm(list.at(strategies, index), AlgorithmRole::smoothing, remaining);
            remaining -= value.size();
            result.chain.push_back(std::move(value));
        } catch (...) {
            Call::current()->capture(frame);
            throw;
        }
    }
    require(list.count(strategies) == count);
    if (auto value = option(env_, parameters, "gradient")) {
        Record input(env_, value);
        result.gradient = rgn::SmoothingGradientSettings{input.number("fidelityWeight"),
                                                         input.number("step"),
                                                         input.number("maximumDisplacement"),
                                                         input.number("convergenceDistance"),
                                                         amount(input, "maximumIterations")};
    }
    if (auto value = option(env_, parameters, "natural")) {
        Record input(env_, value);
        result.natural = rgn::SmoothingNaturalSettings{input.number("maximumDisplacement"),
                                                       input.number("maximumAccelerationError")};
    }
    return result;
}
rgn::NavigationFollowingSettings ValuesReader::following(jobject source) {
    Record v(env_, source);
    std::string strategy;
    if (auto value = option(env_, v, "strategy"))
        strategy = key(value);
    rgn::NavigationFollowingSettings result{{std::move(strategy),
                                             v.number("lookAheadDistance"),
                                             v.number("maximumPhaseCost"),
                                             amount(v, "maximumLookAheadPhases"),
                                             amount(v, "maximumModels"),
                                             amount(v, "maximumFixedJunctions"),
                                             amount(v, "maximumCandidates"),
                                             amount(v, "maximumKeyBytes"),
                                             amount(v, "scratchBytes"),
                                             {},
                                             amount(v, "maximumRecoveryPhases")},
                                            {},
                                            amount(v, "policyBytes")};
    result.useSteeringProgram = v.flag("useSteeringProgram");
    if (auto value = option(env_, v, "adaptive")) {
        Record parameters(env_, value);
        result.selection.adaptive =
            rgn::AdaptiveFollowingSettings{parameters.number("minimumLookAheadDistance"),
                                           parameters.number("lookAheadTime"),
                                           parameters.number("maximumLateralAcceleration")};
    }
    if (auto value = option(env_, v, "avoidance"))
        result.selection.avoidance = avoidance(env_, value);
    if (auto value = option(env_, v, "axes")) {
        Record a(env_, value);
        if (auto input = option(env_, a, "radial"))
            axes_[0] = readText(env_,
                                static_cast<jstring>(input),
                                std::min(caps_.keys, maximumKey_.value_or(caps_.keys)),
                                &work_,
                                memory_);
        caps_.keys -= axes_[0].size();
        if (auto input = option(env_, a, "tangential"))
            axes_[1] = readText(env_,
                                static_cast<jstring>(input),
                                std::min(caps_.keys, maximumKey_.value_or(caps_.keys)),
                                &work_,
                                memory_);
        caps_.keys -= axes_[1].size();
        axes_[2] = readText(env_,
                            static_cast<jstring>(a.object("facing", "Ljava/lang/String;")),
                            std::min(caps_.keys, maximumKey_.value_or(caps_.keys)),
                            &work_,
                            memory_);
        caps_.keys -= axes_[2].size();
        rgn::PathSteeringAxes axes{{axes_[0].data(), axes_[0].size()},
                                   {axes_[1].data(), axes_[1].size()},
                                   {axes_[2].data(), axes_[2].size()}};
        if (auto input = option(env_, a, "tangentNormal"))
            axes.tangentNormal = geometry::vector(env_, input);
        if (auto input = option(env_, a, "facingNormal"))
            axes.facingNormal = geometry::vector(env_, input);
        if (auto input = option(env_, a, "reversalAxis"))
            axes.reversalAxis = geometry::vector(env_, input);
        auto target =
            a.object("facingTarget", "Lrgn/motion/following/OrientedFollowing$FacingTarget;");
        if (enumMatches(env_,
                        target,
                        "rgn/motion/following/OrientedFollowing$FacingTarget",
                        "TRANSLATION",
                        "Lrgn/motion/following/OrientedFollowing$FacingTarget;"))
            axes.facingTarget = rgn::PathFacingTarget::translation;
        else {
            require(enumMatches(env_,
                                target,
                                "rgn/motion/following/OrientedFollowing$FacingTarget",
                                "INDEPENDENT",
                                "Lrgn/motion/following/OrientedFollowing$FacingTarget;"));
            axes.facingTarget = rgn::PathFacingTarget::independent;
        }
        if (auto frame = option(env_, a, "frame"))
            axes.frame = movement::readRevision(env_, frame);
        result.oriented = axes;
    }
    auto values = v.object("weights", "Ljava/util/List;");
    Sequence list(env_);
    const auto count = list.count(values);
    require(count >= 0);
    require(static_cast<std::size_t>(count) <= caps_.weights, Issue::collectionLimit);
    caps_.weights -= count;
    charge(work_, count);
    weights_.reserve(count);
    const auto type = checked(env_, env_.FindClass("java/lang/Double"));
    const auto number = checked(env_, env_.GetMethodID(type, "doubleValue", "()D"));
    for (jint index = 0; index < count; ++index) {
        LocalFrame frame(env_, 16);
        if (!frame.valid())
            throw JavaException{};
        const auto value = list.at(values, index);
        requireInstance(env_, value, type);
        const auto numeric = env_.CallDoubleMethod(value, number);
        pending(env_);
        weights_.push_back(numeric);
    }
    env_.DeleteLocalRef(type);
    result.weights = weights_;
    return result;
}
// K raw key bytes, P pass keys, W weights: O(K+P+W) conversion/copy work,
// assuming constant-time access to the immutable input lists. Raw UTF-8 buffers
// and borrowed axis/weight backing use the bounded conversion PMR resource.
// Ordinary C++ value strings/pass records are separately bounded by aggregate
// key/pass caps; their allocator metadata/standard storage are not PMR metrics.
// The same work grant also covers later native capture/composition/resolution;
// those owners account their own payload. Models/recipes share existing owners.
rgn::NavigationSettings ValuesReader::settings(jobject source) {
    Record v(env_, source);
    rgn::NavigationSettings result{
        algorithm(v.object("strategy", "Lrgn/internal/navigation/AlgorithmKey;"),
                  AlgorithmRole::search,
                  {},
                  bool(option(env_, v, "incremental"))),
        search(env_, v.object("search", "Lrgn/navigation/configuration/NavigationRequest$Search;")),
        checks(env_,
               v.object("checks", "Lrgn/navigation/configuration/NavigationSections$Checks;")),
        sequence(
            env_,
            v.object("sequence", "Lrgn/navigation/configuration/NavigationSections$Sequence;")),
        execution(
            env_,
            v.object("execution", "Lrgn/navigation/configuration/NavigationSections$Execution;")),
        amount(v, "maximumPathBytes")};
    if (auto value = option(env_, v, "incremental"))
        result.incremental = incremental(env_, value);
    if (auto value = option(env_, v, "steering"))
        result.steering = steeringSettings(env_, value);
    if (auto value = option(env_, v, "smoothing"))
        result.smoothing = smoothing(value);
    if (auto value = option(env_, v, "following"))
        result.following = following(value);
    if (auto value = option(env_, v, "steeringAvoidance"))
        result.steeringAvoidance = avoidance(env_, value);
    if (auto value = option(env_, v, "steeringChoice"))
        result.steeringChoice = choice(env_, value, maximumKey_);
    result.routingDomains = domains(
        env_, v.object("domains", "Lrgn/internal/jni/navigation/profile/NativeProfile$Domains;"));
    return result;
}
rgn::NavigationOverrides ValuesReader::overrides(jobject source) {
    Record v(env_, source);
    rgn::NavigationOverrides result;
    if (auto value = option(env_, v, "strategy"))
        result.strategy =
            algorithm(value, AlgorithmRole::search, {}, bool(option(env_, v, "incremental")));
    if (auto value = option(env_, v, "search"))
        result.search = search(env_, value);
    if (auto value = option(env_, v, "checks"))
        result.checks = checks(env_, value);
    if (auto value = option(env_, v, "sequence"))
        result.sequence = sequence(env_, value);
    if (auto value = option(env_, v, "execution"))
        result.execution = execution(env_, value);
    if (auto value =
            optionalPrimitive<jlong>(env_,
                                     v.object("maximumPathBytes", "Ljava/util/OptionalLong;"),
                                     "java/util/OptionalLong",
                                     "getAsLong",
                                     "()J"))
        result.maximumPathBytes = size(*value);
    if (auto value = option(env_, v, "incremental"))
        result.incremental = incremental(env_, value);
    if (auto value = option(env_, v, "steering"))
        result.steering = steeringSettings(env_, value);
    if (auto value = option(env_, v, "smoothing"))
        result.smoothing = smoothing(value);
    if (auto value = option(env_, v, "following"))
        result.following = following(value);
    if (auto value = option(env_, v, "steeringAvoidance"))
        result.steeringAvoidance = avoidance(env_, value);
    if (auto value = option(env_, v, "steeringChoice"))
        result.steeringChoice = choice(env_, value, maximumKey_);
    if (auto value = option(env_, v, "domains"))
        result.routingDomains = domains(env_, value);
    if (auto value = option(env_, v, "routePreference")) {
        charge(work_, 1);
        result.routePreference = routePreference(env_, value, caps_.corridorControlBytes);
    }
    if (auto value = option(env_, v, "partialRoute")) {
        charge(work_, 1);
        result.partialRoute = partialRoute(env_, value);
    }
    return result;
}
rgn::MovementChecks readChecks(JNIEnv& env, jobject source) {
    return checks(env, source);
}
rgn::MovementExecutionSettings readExecution(JNIEnv& env, jobject source) {
    return execution(env, source);
}
rgn::AvoidancePhaseSettings readAvoidance(JNIEnv& env, jobject source) {
    return avoidance(env, source);
}

}
