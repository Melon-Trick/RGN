// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "registry.h"
#include "../../../motion/smoothing/registry_wire.h"
#include "../../support/query_context.h"
#include "../../support/sequence.h"
#include "../../navigation/profile/values.h"
#include "../../navigation/values.h"
#include "../../movement/values.h"
#include "../../movement/context.h"
#include "../../geometry/values.h"
#include "rgn_internal_jni_motion_smoothing_NativeSmoothingPass.h"
#include <rgn/support/quota_resource.h>
#include <array>
#include <limits>
#include <utility>

namespace rgn_java::jni::smoothing {
namespace {
using Status = rgn::MovementStatus;
class PassScope;
thread_local PassScope* activePass{};
class PassScope {
public:
    PassScope(rgn::SmoothingPass& pass, rgn::WorkContext& context, bool publicInspection)
        : pass(pass), query(context), publicInspection(publicInspection),
          previous_(std::exchange(activePass, this)) {}
    ~PassScope() {
        activePass = previous_;
    }
    static PassScope& find(JNIEnv& env, jlong token) {
        auto* scope = QueryScope::find(env, token);
        pending(env);
        if (!activePass || &activePass->query != scope) {
            raise(env, "java/lang/IllegalStateException", "Expired smoothing pass");
            throw JavaException{};
        }
        return *activePass;
    }
    Status outcome(Status result = Status::ready) const {
        const auto resource = movement::resourceStatus(query.failure());
        return failure_ != Status::ready ? failure_ : resource != Status::ready ? resource : result;
    }
    void latch(Status value) {
        if (failure_ == Status::ready && value != Status::ready)
            failure_ = value;
    }
    bool charge(std::size_t count) {
        if (outcome() != Status::ready)
            return false;
        if (!query.context().work.consume(count))
            latch(Status::workLimit);
        return outcome() == Status::ready;
    }
    rgn::SmoothingPass& pass;
    QueryScope query;
    const bool publicInspection;

private:
    PassScope* previous_;
    Status failure_{Status::ready};
};
Status returnedStatus(JNIEnv& env, jobject value) {
    constexpr std::array pairs{std::pair{"READY", Status::ready},
                               std::pair{"INVALID", Status::invalidInput},
                               std::pair{"UNSUPPORTED", Status::unsupported},
                               std::pair{"WORK_LIMIT", Status::workLimit},
                               std::pair{"MEMORY_LIMIT", Status::memoryLimit},
                               std::pair{"STALE", Status::stale},
                               std::pair{"CALLBACK_FAILURE", Status::callbackFailure},
                               std::pair{"REFUSED", Status::refused},
                               std::pair{"ALLOCATION_FAILURE", Status::allocationFailure},
                               std::pair{"NUMERIC_RANGE", Status::numericRange}};
    for (const auto& [name, status] : pairs)
        if (enumMatches(env, value, "rgn/support/Status", name, "Lrgn/support/Status;"))
            return status;
    return Status::callbackFailure;
}
class Callback {
public:
    Callback(JNIEnv& env, jobject function, std::optional<GlobalReference>* publicFailure)
        : dispatch_(env, function, "rgn/internal/jni/motion/smoothing/NativeSmoothingPass", 96),
          publicFailure_(publicFailure) {
        run_ = dispatch_.method(
            env, "run", "(Lrgn/motion/smoothing/SmoothingPass$Strategy;JZ)Ljava/lang/Object;");
    }
    Status operator()(rgn::SmoothingPass& pass, rgn::WorkContext& context) const {
        const auto publicPass = publicFailure_ != nullptr;
        if (publicPass && !context.work.consume(1))
            return Status::workLimit;
        PassScope scope(pass, context, publicPass);
        auto result = dispatch_.call(
            Status::callbackFailure, [&](JNIEnv& env, jclass type, jobject function) {
                const auto output = env.CallStaticObjectMethod(
                    type, run_, function, scope.query.token(), jboolean(publicPass));
                pending(env);
                if (publicFailure_ && output) {
                    const auto throwable = checked(env, env.FindClass("java/lang/Throwable"));
                    if (env.IsInstanceOf(output, throwable)) {
                        if (!*publicFailure_)
                            publicFailure_->emplace(env, output);
                        return Status::callbackFailure;
                    }
                }
                if (const auto refusal = scope.outcome(); refusal != Status::ready)
                    return refusal;
                if (publicFailure_ && !output) {
                    // Reject a missing result under a live grant through the same diagnostic
                    // as a host error, so the final world revision check can still run.
                    if (!*publicFailure_)
                        publicFailure_->emplace(
                            env, construct(env, "java/lang/NullPointerException", "()V"));
                    return Status::callbackFailure;
                }
                Record record(env, output);
                const auto work = record.wide("work");
                if (work < 0)
                    return Status::invalidInput;
                if (!context.work.consume(static_cast<std::uint64_t>(work)))
                    return Status::workLimit;
                return returnedStatus(env, record.object("status", "Lrgn/support/Status;"));
            });
        return scope.outcome(result);
    }

private:
    CallbackDispatch dispatch_;
    std::optional<GlobalReference>* const publicFailure_;
    jmethodID run_{};
};
jobject trial(JNIEnv& env, rgn::SmoothingTrial value) {
    return construct(env,
                     "rgn/motion/smoothing/SmoothingPass$Trial",
                     "(Lrgn/support/Status;Z)V",
                     movement::publicStatus(env, value.status),
                     jboolean(value.accepted));
}
template <class Function>
rgn::SmoothingTrial apply(PassScope& scope, Function&& function) {
    if (!scope.charge(1))
        return {scope.outcome(), false};
    try {
        // The real trial may synchronously call host physics/model queries.
        // Suspend only identity visibility; retained scratch and credit are unchanged.
        SuspendedQueryScope suspended(scope.query);
        return function();
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        scope.latch(Status::memoryLimit);
    } catch (const std::bad_alloc&) {
        scope.latch(Status::allocationFailure);
    } catch (...) {
        scope.latch(Status::callbackFailure);
        throw;
    }
    return {scope.outcome(), false};
}
}
rgn::SmoothingFunction
callback(JNIEnv& env, jobject value, std::optional<GlobalReference>* publicFailure) {
    required(env, value);
    auto owner = std::make_shared<Callback>(env, value, publicFailure);
    return [owner = std::move(owner)](rgn::SmoothingPass& pass, rgn::WorkContext& context) {
        return (*owner)(pass, context);
    };
}
}
using namespace rgn_java::jni;
namespace smoothing = rgn_java::jni::smoothing;
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_smoothing_NativeSmoothingPass_inspectValue(
    JNIEnv* env, jclass, jlong token) {
    return invokeValue<jobject>(*env, [&] {
        auto& scope = smoothing::PassScope::find(*env, token);
        scope.charge(1);
        auto& pass = scope.pass;
        auto& work = scope.query.context().work;
        return construct(*env,
                         "rgn/motion/smoothing/SmoothingPass$Info",
                         "(Lrgn/support/Status;JJJJJJZ)V",
                         movement::publicStatus(*env, scope.outcome()),
                         static_cast<jlong>(pass.phases().size()),
                         static_cast<jlong>(pass.position()),
                         static_cast<jlong>(pass.windowEnd()),
                         static_cast<jlong>(pass.attemptsRemaining()),
                         static_cast<jlong>(work.limit() - work.used()),
                         static_cast<jlong>(pass.settings().maximumScratchBytes),
                         jboolean(pass.reshapingAllowed()));
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_smoothing_NativeSmoothingPass_configurationValue(JNIEnv* env,
                                                                              jclass,
                                                                              jlong token,
                                                                              jobject limits) {
    return invokeValue<jobject>(*env, [&] {
        auto& scope = smoothing::PassScope::find(*env, token);
        Record bounded(*env, limits);
        const auto& settings = scope.pass.settings();
        const auto strategies = settings.strategies();
        const auto cap = navigation::size(bounded.wide("maximumWireBytes"));
        const auto maximumKeys = navigation::size(bounded.wide("maximumKeyBytes"));
        const auto maximumPasses = navigation::size(bounded.wide("maximumPasses"));
        using enum smoothing::Status;
        const auto finish = [&](smoothing::Status status, std::size_t keys, std::size_t bytes) {
            return construct(
                *env,
                "rgn/motion/smoothing/SmoothingPass$ConfigurationResult",
                "(Lrgn/support/Status;Ljava/util/Optional;JJ)V",
                movement::publicStatus(*env, status),
                optional(*env, status == ready ? profile::smoothingValue(*env, settings) : nullptr),
                static_cast<jlong>(keys),
                static_cast<jlong>(bytes));
        };
        if (scope.publicInspection) {
            // P strategies/K key bytes: O(P+K) copied values, O(P) admission
            // work and O(1) admission state. The borrowed native keys stay in
            // the settings. Wire and credits describe the public inspection.
            const auto& layout = rgn_java::smoothing::registryWireLayout;
            const auto fixed = layout.inspection + layout.key;
            if (fixed > cap)
                return finish(memoryLimit, 0, 0);
            if (!scope.charge(1))
                return finish(scope.outcome(), 0, fixed);
            if (strategies.size() > maximumPasses || strategies.size() > maximumKeys
                || strategies.size() > cap - fixed
                || strategies.size() > std::numeric_limits<jint>::max())
                return finish(memoryLimit, 0, fixed);
            std::size_t copied = 0;
            for (const auto& key : strategies) {
                if (!scope.charge(1))
                    return finish(scope.outcome(), copied, fixed + copied);
                if (key.size() > maximumKeys - copied || key.size() > cap - fixed - copied
                    || key.size() > std::numeric_limits<jint>::max())
                    return finish(memoryLimit, copied, fixed + copied);
                copied += key.size();
            }
            return finish(ready, copied, fixed + copied);
        }
        std::size_t keys = 0, bytes = sizeof(rgn::SmoothingSettings);
        if (!scope.charge(strategies.size())) { /* retain the first refusal */
        } else if (strategies.size() > maximumPasses || bytes > cap)
            scope.latch(memoryLimit);
        else
            for (const auto& key : strategies) {
                if (sizeof(std::string) > cap - bytes
                    || key.size() > cap - bytes - sizeof(std::string)) {
                    scope.latch(memoryLimit);
                    break;
                }
                bytes += sizeof(std::string) + key.size();
                keys += key.size();
                if (!scope.charge(key.size()))
                    break;
            }
        if (keys > maximumKeys)
            scope.latch(memoryLimit);
        return finish(scope.outcome(), keys, bytes);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_smoothing_NativeSmoothingPass_phaseValue(
    JNIEnv* env, jclass, jlong token, jlong index) {
    return invokeValue<jobject>(*env, [&] {
        auto& scope = smoothing::PassScope::find(*env, token);
        auto status = scope.charge(1) ? smoothing::Status::ready : scope.outcome();
        jobject phase{};
        const auto position = navigation::size(index);
        if (status == smoothing::Status::ready && position < scope.pass.phases().size()) {
            const auto& value = scope.pass.phases()[position];
            const auto candidate = movement::candidate(*env, value.candidate);
            Record record(*env, candidate);
            phase = construct(*env,
                              "rgn/motion/smoothing/SmoothingPass$TimedPhase",
                              "(Lrgn/movement/MovementPhase;DD)V",
                              record.object("phase", "Lrgn/movement/MovementPhase;"),
                              value.begin,
                              value.end);
        }
        return construct(*env,
                         "rgn/motion/smoothing/SmoothingPass$PhaseResult",
                         "(Lrgn/support/Status;Ljava/util/Optional;)V",
                         phase || status != smoothing::Status::ready
                             ? movement::publicStatus(*env, status)
                             : rgn_java::jni::status(*env, "ABSENT"),
                         optional(*env, phase));
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_smoothing_NativeSmoothingPass_keepValue(
    JNIEnv* env, jclass, jlong token) {
    return invokeValue<jobject>(*env, [&] {
        auto& scope = smoothing::PassScope::find(*env, token);
        return movement::publicStatus(*env, smoothing::apply(scope, [&] {
                                                return rgn::SmoothingTrial{scope.pass.keep(), true};
                                            }).status);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_smoothing_NativeSmoothingPass_shortcutValue(
    JNIEnv* env, jclass, jlong token, jlong end) {
    return invokeValue<jobject>(*env, [&] {
        auto& scope = smoothing::PassScope::find(*env, token);
        return smoothing::trial(*env, smoothing::apply(scope, [&] {
            return scope.pass.shortcut(navigation::size(end));
        }));
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_smoothing_NativeSmoothingPass_reshapeValue(
    JNIEnv* env, jclass, jlong token, jobject input, jobject constraints) {
    return invokeValue<jobject>(*env, [&] {
        auto& scope = smoothing::PassScope::find(*env, token);
        return smoothing::trial(*env, smoothing::apply(scope, [&] {
            // K knots: O(K) conversion and temporary native payload in the
            // existing scratch; no copied sequence/model/graph or renewed grant.
            Sequence list(*env);
            const auto count = list.count(input);
            if (count < 0) {
                scope.latch(smoothing::Status::invalidInput);
                return rgn::SmoothingTrial{scope.outcome(), false};
            }
            if (static_cast<std::size_t>(count) > scope.pass.settings().maximumSpan) {
                scope.latch(smoothing::Status::memoryLimit);
                return rgn::SmoothingTrial{scope.outcome(), false};
            }
            if (!scope.charge(count))
                return rgn::SmoothingTrial{scope.outcome(), false};
            std::pmr::vector<rgn::SmoothingKnot> knots(&scope.query.context().memory);
            knots.reserve(count);
            const auto type =
                checked(*env, env->FindClass("rgn/motion/smoothing/SmoothingPass$Knot"));
            for (jint i = 0; i < count; ++i) {
                LocalFrame frame(*env, 16);
                if (!frame.valid())
                    throw JavaException{};
                const auto value = list.at(input, i);
                requireInstance(*env, value, type);
                Record knot(*env, value);
                knots.push_back(
                    {geometry::vector(*env, knot.object("position", "Lrgn/geometry/Vec3;")),
                     geometry::vector(*env, knot.object("velocity", "Lrgn/geometry/Vec3;")),
                     knot.number("time")});
            }
            env->DeleteLocalRef(type);
            if (!constraints)
                return scope.pass.reshape(knots);
            Record values(*env, constraints);
            return scope.pass.reshape(knots,
                                      {values.number("maximumAccelerationError"),
                                       values.flag("zeroBoundaryAcceleration")});
        }));
    });
}
