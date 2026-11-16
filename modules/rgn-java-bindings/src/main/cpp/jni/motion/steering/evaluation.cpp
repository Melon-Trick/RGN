// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "registry.h"
#include "choice.h"
#include "controls.h"
#include "choice_controls.h"
#include "detail/choice_source.h"
#include "detail/observation_table.h"
#include "../../navigation/profile/profile.h"
#include "../../navigation/profile/values.h"
#include "../../navigation/values.h"
#include "../../movement/values.h"
#include "../../geometry/values.h"
#include "../../support/sequence.h"
#include "../../support/text.h"
#include "rgn_internal_jni_motion_steering_NativeRegistry.h"
#include <rgn/navigation/navigation.h>
#include <cmath>
#include <rgn/support/quota_resource.h>

namespace rgn_java::jni::steering {
namespace {
using Kind = rgn::SteeringStatus;
RegistryState& state(jlong handle) {
    return *reinterpret_cast<RegistryPeer*>(static_cast<std::uintptr_t>(handle))->state;
}
}
void requireCompatible(const CompositionData& data,
                       const rgn::SteeringSettings& settings,
                       ResponseCheck check) {
    // O(1) time and scratch. Configured operations accept assertions about their
    // settings. The raw evaluator receives two copies and requires full agreement.
    const bool matchingCopies = check == ResponseCheck::matchingCopies;
    const auto plane = settings.plane ? std::optional{settings.plane->responseTime} : std::nullopt;
    if (((matchingCopies || data.planeResponse) && data.planeResponse != plane)
        || ((matchingCopies || data.rendezvousResponse)
            && data.rendezvousResponse != settings.rendezvousResponseTime))
        throw Refusal{Kind::invalidSettings};
}
void applyObservationSettings(const CompositionData& data, rgn::SteeringSettings& settings) {
    // Only the two settings owned by the public ExtendedComposition. Fixed
    // physical/profile consumers still use requireCompatible, never this path.
    settings.plane = data.planeResponse
                         ? std::optional{rgn::SteeringPlaneSettings{*data.planeResponse}}
                         : std::nullopt;
    settings.rendezvousResponseTime = data.rendezvousResponse;
}
namespace {
std::optional<rgn::SteeringEpoch> epoch(JNIEnv& env, jobject input) {
    if (const auto value = optionalValue(env, input)) {
        const auto type = checked(env, env.FindClass("rgn/motion/steering/Steering$Epoch"));
        requireInstance(env, value, type);
        env.DeleteLocalRef(type);
        return readEpoch(env, value);
    }
    return {};
}
}
jobject preferenceValue(JNIEnv& env, const rgn::SteeringEvaluation& value, bool measured) {
    navigation::reserveLocals(env);
    const auto result = construct(
        env,
        "rgn/internal/jni/motion/steering/NativeRegistry$Preference",
        "(Lrgn/support/Status;Lrgn/internal/jni/motion/steering/NativeRegistry$Detail;Lrgn/motion/steering/Steering$Issue;Ljava/util/Optional;Ljava/util/Optional;ZLjava/util/OptionalDouble;Ljava/util/OptionalLong;Ljava/util/Optional;Ljava/util/Optional;Ljava/util/Optional;)V",
        status(env, statusName(value.status)),
        detailValue(env, value.status),
        issueValue(env, value.status),
        optional(env, value.velocity ? geometry::vector(env, *value.velocity) : nullptr),
        optional(env,
                 value.angularVelocity ? geometry::vector(env, *value.angularVelocity) : nullptr),
        jboolean(value.passiveTranslation),
        numberValue(env, value.terminalSpeedLimit),
        movement::optionalLong(
            env, value.branch ? std::optional<std::uint64_t>{*value.branch} : std::nullopt),
        optional(env,
                 value.configuration ? movement::revision(env, *value.configuration) : nullptr),
        optional(env, value.epoch ? epochValue(env, *value.epoch) : nullptr),
        optional(env,
                 measured ? construct(env,
                                      "rgn/internal/jni/motion/steering/NativeRegistry$Statistics",
                                      "(JJ)V",
                                      static_cast<jlong>(value.statistics.work),
                                      static_cast<jlong>(value.statistics.peakBytes))
                          : nullptr));
    return result;
}
namespace {
jobject evaluationValue(JNIEnv& env,
                        const rgn::SteeringEvaluation& value,
                        std::uint64_t work,
                        std::size_t conversion,
                        std::size_t scratch,
                        std::size_t inputBytes,
                        bool measured) {
    const auto cause = Call::current()->cause();
    const auto result = construct(
        env,
        "rgn/internal/jni/motion/steering/NativeRegistry$Evaluation",
        "(Lrgn/internal/jni/motion/steering/NativeRegistry$Preference;JJJJLjava/util/Optional;)V",
        preferenceValue(env, value, measured),
        static_cast<jlong>(work),
        static_cast<jlong>(conversion),
        static_cast<jlong>(scratch),
        static_cast<jlong>(inputBytes),
        optional(env, cause));
    Call::current()->resultOwnsCause(cause);
    return result;
}
template <class Function>
jobject evaluate(JNIEnv& env, jobject limits, Function&& function, jobject input = nullptr) {
    Record bounded(env, limits);
    rgn::WorkBudget work(amount(bounded.wide("work")));
    rgn::QuotaResource conversion(amount(bounded.wide("conversionBytes")),
                                  *std::pmr::new_delete_resource());
    rgn::QuotaResource scratch(amount(bounded.wide("scratchBytes")),
                               *std::pmr::new_delete_resource());
    rgn::SteeringEvaluation result{Kind::invalidInput, {}};
    bool measured = false;
    std::size_t inputBytes{};
    try {
        if (!work.consume(1))
            throw Refusal{Kind::workLimit};
        Reader reader(env, work, conversion, amount(bounded.wide("maximumKeyBytes")));
        reader.limitPayloadBytes(amount(bounded.wide("maximumInputBytes")));
        struct Usage {
            Reader& reader;
            std::size_t& bytes;
            ~Usage() {
                bytes = reader.payloadBytes();
            }
        } usage{reader, inputBytes};
        std::optional<rgn::SourceRevision> configuration;
        if (input) {
            // Fixed input metadata plus the reader's visited shapes/UTF-8 keys.
            // O(1) metadata, O(N+K) data for N terms and K key bytes. Logical
            // input is independent of PMR peak, native scratch and JVM storage.
            reader.reservePayloadBytes(sizeof(rgn::MovementState) + sizeof(rgn::SteeringSettings)
                                       + sizeof(double) + sizeof(rgn::SourceRevision)
                                       + sizeof(std::optional<rgn::SteeringEpoch>));
            Record values(env, input);
            if (auto revision =
                    optionalValue(env, values.object("configuration", "Ljava/util/Optional;"))) {
                const auto type = checked(env, env.FindClass("rgn/support/Revision"));
                requireInstance(env, revision, type);
                env.DeleteLocalRef(type);
                configuration = movement::readRevision(env, revision);
                if (!configuration->identity || !configuration->revision)
                    throw Refusal{Kind::invalidInput};
            }
        }
        result =
            function(reader, work, conversion, scratch, amount(bounded.wide("maximumEntries")));
        if (configuration)
            result.configuration = configuration;
        measured = true;
        if (result.status == Kind::allocationFailure
            && (conversion.exhausted() || scratch.exhausted()))
            result.status = Kind::memoryLimit;
    } catch (const Refusal& error) {
        result.status = error.status;
    } catch (const profile::Refusal&) {
        result.status = Kind::invalidSettings;
    } catch (const TextError& error) {
        result.status = error.failure == TextFailure::workLimit     ? Kind::workLimit
                        : error.failure == TextFailure::memoryLimit ? Kind::memoryLimit
                                                                    : Kind::invalidInput;
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        result.status = Kind::memoryLimit;
    } catch (const std::bad_alloc&) {
        result.status = Kind::allocationFailure;
    }
    return evaluationValue(
        env, result, work.used(), conversion.peak(), scratch.peak(), inputBytes, measured);
}
}
}
using namespace rgn_java::jni;
namespace steering = rgn_java::jni::steering;
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_steering_NativeRegistry_evaluateValue(
    JNIEnv* env, jclass, jlong handle, jobject input, jobject terms, jobject limits) {
    return invoke<jobject>(*env, [&] {
        return steering::evaluate(
            *env,
            limits,
            [&](auto& reader, auto& work, auto&, auto& scratch, std::size_t maximum) {
                Record v(*env, input);
                const auto settings = profile::readSteeringSettings(
                    *env,
                    v.object("settings",
                             "Lrgn/navigation/configuration/NavigationSections$SteeringSettings;"));
                const auto observed =
                    movement::readState(*env, v.object("observed", "Lrgn/movement/State;"));
                return steering::state(handle).value.evaluate(
                    reader.terms(terms, maximum),
                    observed,
                    v.number("interval"),
                    settings,
                    work,
                    scratch,
                    steering::epoch(*env, v.object("epoch", "Ljava/util/Optional;")));
            },
            input);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_steering_NativeRegistry_composeValue(
    JNIEnv* env, jclass, jlong handle, jobject input, jobject composition, jobject limits) {
    return invoke<jobject>(*env, [&] {
        return steering::evaluate(
            *env,
            limits,
            [&](auto& reader, auto& work, auto&, auto& scratch, std::size_t maximum) {
                if (!maximum)
                    throw steering::Refusal{rgn::SteeringStatus::termLimit};
                Record v(*env, input);
                auto settings = profile::readSteeringSettings(
                    *env,
                    v.object("settings",
                             "Lrgn/navigation/configuration/NavigationSections$SteeringSettings;"));
                const auto observed =
                    movement::readState(*env, v.object("observed", "Lrgn/movement/State;"));
                steering::CompositionData data;
                reader.composition(composition, data);
                if (v.flag("observationSettings"))
                    steering::applyObservationSettings(data, settings);
                else
                    steering::requireCompatible(
                        data, settings, steering::ResponseCheck::matchingCopies);
                return steering::state(handle).value.compose(
                    data.value,
                    observed,
                    v.number("interval"),
                    settings,
                    work,
                    scratch,
                    steering::epoch(*env, v.object("epoch", "Ljava/util/Optional;")));
            },
            input);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_steering_NativeRegistry_profileValue(JNIEnv* env,
                                                                  jclass,
                                                                  jlong handle,
                                                                  jobject source,
                                                                  jobject state,
                                                                  jdouble interval,
                                                                  jobject epoch,
                                                                  jobject inputs,
                                                                  jobject limits,
                                                                  jboolean compose) {
    return invoke<jobject>(*env, [&] {
        return steering::evaluate(
            *env, limits, [&](auto& reader, auto& work, auto&, auto& scratch, std::size_t maximum) {
                const auto configuration =
                    readPeer<profile::ProfilePeer>(
                        *env, source, "rgn/internal/jni/navigation/profile/NativeProfile")
                        .value.configuration;
                rgn::NavigationBuilder builder;
                builder.configuration(configuration);
                const auto observed = movement::readState(*env, state);
                const auto current = steering::epoch(*env, epoch);
                const auto& settings = configuration.values().steering;
                if (!settings)
                    throw steering::Refusal{rgn::SteeringStatus::invalidSettings};
                if (!compose)
                    return builder.steer(steering::state(handle).value,
                                         reader.terms(inputs, maximum),
                                         observed,
                                         interval,
                                         work,
                                         scratch,
                                         current);
                Sequence list(*env);
                const auto count = list.count(inputs);
                if (count < 0)
                    throw steering::Refusal{rgn::SteeringStatus::invalidInput};
                if (static_cast<std::size_t>(count) > maximum)
                    throw steering::Refusal{rgn::SteeringStatus::termLimit};
                if (configuration.values().steeringChoice
                    && std::holds_alternative<rgn::SteeringProgram>(
                        *configuration.values().steeringChoice)) {
                    steering::ObservationTable table(*env, inputs, reader, *settings);
                    return builder.composeSteering(
                        steering::state(handle).value,
                        rgn::SteeringProgramQuery{static_cast<std::size_t>(count), table},
                        observed,
                        interval,
                        work,
                        scratch,
                        current);
                }
                if (count != 1)
                    throw steering::Refusal{rgn::SteeringStatus::invalidInput};
                steering::CompositionData data;
                reader.composition(list.at(inputs, 0), data);
                steering::requireCompatible(data, *settings);
                return builder.composeSteering(steering::state(handle).value,
                                               data.value,
                                               observed,
                                               interval,
                                               work,
                                               scratch,
                                               current);
            });
    });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_steering_NativeRegistry_choiceControlsValue(JNIEnv* env, jclass) {
    return invokeValue<jobject>(*env, [&] {
        return generated::copyValue(*env,
                                    steering::Controls{sizeof(steering::ChoicePeer),
                                                       sizeof(steering::CompositionData),
                                                       sizeof(rgn::SteeringRecipeAxes)});
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_steering_NativeRegistry_choiceValue(JNIEnv* env,
                                                                 jclass,
                                                                 jlong handle,
                                                                 jobject selected,
                                                                 jobject input,
                                                                 jobject composition,
                                                                 jobject source,
                                                                 jobject limits,
                                                                 jlong maximumSourceBytes) {
    return invoke<jobject>(*env, [&] {
        return steering::evaluate(
            *env,
            limits,
            [&](auto& reader, auto& work, auto& conversion, auto& scratch, std::size_t maximum) {
                using Kind = rgn::SteeringStatus;
                const auto choice =
                    readPeer<steering::ChoicePeer>(
                        *env, selected, "rgn/internal/jni/motion/steering/NativeChoice")
                        .value;
                const bool program = std::holds_alternative<rgn::SteeringProgram>(choice);
                if (program != bool(source) || program == bool(composition))
                    throw steering::Refusal{Kind::invalidInput};
                const auto count =
                    program ? std::get<rgn::SteeringProgram>(choice).statistics().choices : 1;
                if (count > maximum)
                    throw steering::Refusal{Kind::termLimit};
                Record values(*env, input);
                auto settings = profile::readSteeringSettings(
                    *env,
                    values.object(
                        "settings",
                        "Lrgn/navigation/configuration/NavigationSections$SteeringSettings;"));
                const auto observed =
                    movement::readState(*env, values.object("observed", "Lrgn/movement/State;"));
                const auto current =
                    steering::epoch(*env, values.object("epoch", "Ljava/util/Optional;"));
                const bool observationSettings = values.flag("observationSettings");
                // Reject scalar/settings shape errors before invoking host acquisition;
                // the registry remains authoritative for strategy/observation validity.
                const auto interval = values.number("interval");
                if (!rgn::validSteeringSettings(settings))
                    throw steering::Refusal{Kind::invalidSettings};
                if (!observed.position.finite() || !observed.velocity.finite()
                    || !std::isfinite(interval) || interval <= 0
                    || (current
                        && (!current->frame.identity || !current->frame.revision
                            || !std::isfinite(current->time))))
                    throw steering::Refusal{Kind::invalidInput};
                if (!std::isfinite(observed.velocity.length()))
                    throw steering::Refusal{Kind::numericRange};
                const auto before = work.used();
                rgn::SteeringProgramBinding bound{Kind::invalidInput, {}, {}, 0};
                if (program) {
                    steering::ChoiceSource observations(*env,
                                                        source,
                                                        reader,
                                                        settings,
                                                        conversion,
                                                        steering::amount(maximumSourceBytes),
                                                        observationSettings ? &settings : nullptr,
                                                        steering::ResponseCheck::matchingCopies);
                    bound = std::get<rgn::SteeringProgram>(choice).bind(
                        rgn::SteeringProgramQuery{count, observations}, observed, work);
                } else {
                    steering::CompositionData data;
                    // Standalone recipe keys occupy the caller's wire quota;
                    // the fixed array owns at most six UTF-8 slices through bind.
                    // K key bytes use O(K) wire storage, with no conversion list.
                    std::optional<steering::Reader::CompositionKeys> wireKeys;
                    if (!handle)
                        wireKeys.emplace(
                            steering::amount(Record(*env, limits).wide("maximumInputBytes")));
                    reader.composition(composition, data, true, wireKeys ? &*wireKeys : nullptr);
                    if (observationSettings)
                        steering::applyObservationSettings(data, settings);
                    else
                        steering::requireCompatible(
                            data, settings, steering::ResponseCheck::matchingCopies);
                    auto recipe = std::get<rgn::SteeringRecipe>(choice).bind(data.value, work);
                    bound = {recipe.status, {}, std::move(recipe.composition), recipe.work};
                }
                rgn::SteeringEvaluation result{bound.status, {}};
                if (bound.composition) {
                    auto data = bound.composition->view();
                    // Explicit builtin composition has no Java registry owner. B
                    // catalogue entries: transient O(B log B) standard setup, O(B)
                    // nodes outside PMR; calculations/caps use this same path.
                    std::optional<rgn::SteeringRegistry> integrated;
                    if (!handle)
                        integrated.emplace();
                    const auto& registry = handle ? steering::state(handle).value : *integrated;
                    result = registry.compose(
                        data, observed, interval, settings, work, scratch, current);
                }
                result.branch = bound.branch;
                result.statistics.work = work.used() - before;
                return result;
            },
            input);
    });
}
