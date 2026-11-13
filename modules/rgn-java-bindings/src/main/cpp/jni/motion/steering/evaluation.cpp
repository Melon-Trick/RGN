// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "registry.h"
#include "../../navigation/profile/profile.h"
#include "../../navigation/profile/values.h"
#include "../../navigation/values.h"
#include "../../movement/values.h"
#include "../../geometry/values.h"
#include "../../support/sequence.h"
#include "../../support/text.h"
#include "rgn_internal_jni_motion_steering_NativeRegistry.h"
#include <rgn/navigation/navigation.h>
#include <rgn/support/quota_resource.h>

namespace rgn_java::jni::steering {
namespace {
using Kind = rgn::SteeringStatus;
RegistryState& state(jlong handle) {
    return *reinterpret_cast<RegistryPeer*>(static_cast<std::uintptr_t>(handle))->state;
}
void compatible(const CompositionData& data, const rgn::SteeringSettings& settings) {
    if (data.planeResponse
            != (settings.plane ? std::optional{settings.plane->responseTime} : std::nullopt)
        || data.rendezvousResponse != settings.rendezvousResponseTime)
        throw Refusal{Kind::invalidSettings};
}
std::optional<rgn::SteeringEpoch> epoch(JNIEnv& env, jobject input) {
    if (const auto value = optionalValue(env, input)) {
        const auto type = checked(env, env.FindClass("rgn/motion/steering/Steering$Epoch"));
        requireInstance(env, value, type);
        env.DeleteLocalRef(type);
        return readEpoch(env, value);
    }
    return {};
}
jobject report(JNIEnv& env,
               const rgn::SteeringEvaluation& value,
               std::uint64_t work,
               std::size_t conversion,
               std::size_t scratch,
               bool measured) {
    navigation::reserveLocals(env);
    const auto cause = Call::current()->cause();
    const auto result = construct(
        env,
        "rgn/internal/jni/motion/steering/NativeRegistry$Evaluation",
        "(Lrgn/support/Status;Lrgn/internal/jni/motion/steering/NativeRegistry$Detail;Ljava/util/Optional;Ljava/util/Optional;ZLjava/util/OptionalDouble;Ljava/util/OptionalLong;Ljava/util/Optional;Ljava/util/Optional;JJJLjava/util/Optional;Ljava/util/Optional;)V",
        status(env, statusName(value.status)),
        detailValue(env, value.status),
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
        static_cast<jlong>(work),
        static_cast<jlong>(conversion),
        static_cast<jlong>(scratch),
        optional(env,
                 measured ? construct(env,
                                      "rgn/internal/jni/motion/steering/NativeRegistry$Statistics",
                                      "(JJ)V",
                                      static_cast<jlong>(value.statistics.work),
                                      static_cast<jlong>(value.statistics.peakBytes))
                          : nullptr),
        optional(env, cause));
    Call::current()->resultOwnsCause(cause);
    return result;
}
template <class Function>
jobject evaluate(JNIEnv& env, jobject limits, Function&& function) {
    Record bounded(env, limits);
    rgn::WorkBudget work(amount(bounded.wide("work")));
    rgn::QuotaResource conversion(amount(bounded.wide("conversionBytes")),
                                  *std::pmr::new_delete_resource());
    rgn::QuotaResource scratch(amount(bounded.wide("scratchBytes")),
                               *std::pmr::new_delete_resource());
    rgn::SteeringEvaluation result{Kind::invalidInput, {}};
    bool measured = false;
    try {
        if (!work.consume(1))
            throw Refusal{Kind::workLimit};
        Reader reader(env, work, conversion, amount(bounded.wide("maximumKeyBytes")));
        result =
            function(reader, work, conversion, scratch, amount(bounded.wide("maximumEntries")));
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
    return report(env, result, work.used(), conversion.peak(), scratch.peak(), measured);
}
// A complete input table is not permission to read inactive entries. This
// stack adapter reads/binds only the native program's selected branch. O(1)
// owner state plus O(K) selected keys in the existing conversion cap; no table,
// input graph or recipe copies retained. VM/List producer costs excluded.
class ChoiceTable final : public rgn::SteeringObservationSource {
public:
    ChoiceTable(JNIEnv& env, jobject inputs, Reader& reader, const rgn::SteeringSettings& settings)
        : env_(env), inputs_(inputs), reader_(reader), settings_(settings) {}
    rgn::SteeringRecipeBinding
    acquire(std::size_t branch, const rgn::SteeringRecipe& recipe, rgn::WorkBudget& work) override {
        LocalFrame frame(env_, 192);
        auto* call = Call::current();
        if (!frame.valid()) {
            call->capture(frame);
            return {Kind::callbackFailure, {}, {}};
        }
        auto result = invokeValue<rgn::SteeringRecipeBinding>(env_, [&] {
            try {
                Sequence list(env_);
                CompositionData data;
                reader_.composition(list.at(inputs_, static_cast<jint>(branch)), data);
                compatible(data, settings_);
                return recipe.bind(data.value, work);
            } catch (const Refusal& error) {
                return rgn::SteeringRecipeBinding{error.status, {}, {}};
            } catch (const TextError& error) {
                return rgn::SteeringRecipeBinding{
                    error.failure == TextFailure::workLimit     ? Kind::workLimit
                    : error.failure == TextFailure::memoryLimit ? Kind::memoryLimit
                                                                : Kind::invalidInput,
                    {},
                    {}};
            } catch (const rgn::QuotaResource::LimitExceeded&) {
                return rgn::SteeringRecipeBinding{Kind::memoryLimit, {}, {}};
            }
        });
        call->capture(frame);
        return call->failed() ? rgn::SteeringRecipeBinding{Kind::callbackFailure, {}, {}} : result;
    }

private:
    JNIEnv& env_;
    jobject inputs_;
    Reader& reader_;
    const rgn::SteeringSettings& settings_;
};
}
}
using namespace rgn_java::jni;
namespace steering = rgn_java::jni::steering;
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_steering_NativeRegistry_evaluateValue(
    JNIEnv* env, jclass, jlong handle, jobject input, jobject terms, jobject limits) {
    return invoke<jobject>(*env, [&] {
        return steering::evaluate(
            *env, limits, [&](auto& reader, auto& work, auto&, auto& scratch, std::size_t maximum) {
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
            });
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_steering_NativeRegistry_composeValue(
    JNIEnv* env, jclass, jlong handle, jobject input, jobject composition, jobject limits) {
    return invoke<jobject>(*env, [&] {
        return steering::evaluate(
            *env, limits, [&](auto& reader, auto& work, auto&, auto& scratch, std::size_t maximum) {
                if (!maximum)
                    throw steering::Refusal{rgn::SteeringStatus::termLimit};
                Record v(*env, input);
                const auto settings = profile::readSteeringSettings(
                    *env,
                    v.object("settings",
                             "Lrgn/navigation/configuration/NavigationSections$SteeringSettings;"));
                const auto observed =
                    movement::readState(*env, v.object("observed", "Lrgn/movement/State;"));
                steering::CompositionData data;
                reader.composition(composition, data);
                steering::compatible(data, settings);
                return steering::state(handle).value.compose(
                    data.value,
                    observed,
                    v.number("interval"),
                    settings,
                    work,
                    scratch,
                    steering::epoch(*env, v.object("epoch", "Ljava/util/Optional;")));
            });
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
                    steering::ChoiceTable table(*env, inputs, reader, *settings);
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
                steering::compatible(data, *settings);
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
