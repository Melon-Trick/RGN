// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "choice_source.h"
#include "recipe_view.h"
#include "../choice.h"
#include "../../../support/query_context.h"
#include "../../../support/text.h"
#include "rgn_internal_jni_motion_steering_NativeChoiceCallbacks.h"
#include <bit>
#include <rgn/support/quota_resource.h>
namespace rgn_java::jni::steering {
namespace {
using Kind = rgn::SteeringStatus;
thread_local RecipeView* activeRecipe{};
RecipeView& view(JNIEnv& env, jlong token) {
    auto* scope = QueryScope::find(env, token);
    if (!scope)
        throw JavaException{};
    if (!activeRecipe || &activeRecipe->scope != scope) {
        raise(env, "java/lang/IllegalStateException", "Expired or foreign recipe acquisition");
        throw JavaException{};
    }
    return *activeRecipe;
}
}
RecipeView::RecipeView(QueryScope& query, const rgn::SteeringRecipe& selected, Reader& values)
    : scope(query), recipe(selected), reader(values) {
    if (activeRecipe)
        throw std::logic_error("Nested recipe acquisition");
    activeRecipe = this;
}
RecipeView::~RecipeView() {
    activeRecipe = nullptr;
}
ChoiceSource::ChoiceSource(JNIEnv& env,
                           jobject source,
                           Reader& reader,
                           const rgn::SteeringSettings& settings,
                           std::pmr::memory_resource& memory,
                           std::size_t bytes,
                           rgn::SteeringSettings* observationSettings,
                           ResponseCheck responseCheck)
    : dispatch_(env, source, "rgn/internal/jni/motion/steering/NativeChoiceCallbacks", 192),
      reader_(reader), settings_(settings), memory_(memory), maximumBytes_(bytes),
      observationSettings_(observationSettings), responseCheck_(responseCheck) {
    acquire_ = dispatch_.method(
        env,
        "acquire",
        "(Lrgn/motion/steering/SteeringProgram$ObservationSource;JJ)Lrgn/motion/steering/SteeringProgram$Observation;");
}
jobject ChoiceSource::recipe(JNIEnv& env, jlong token) {
    auto& selected = view(env, token);
    if (selected.issue != Kind::ready)
        return nullptr;
    if (selected.copied)
        throw std::logic_error("Recipe snapshot is cached by its scoped Java view");
    selected.copied = true;
    try {
        // Six fixed roles/K selected characters: O(1) native stack/control and
        // O(K) charged work/copy. Both key and source-payload caps debit BEFORE
        // creating Java metadata; inactive recipes are never inspected/copied.
        // Standard/VM/allocator costs remain outside the logical payload cap.
        selected.reader.reservePayloadBytes(sizeof(rgn::SteeringRecipeAxes));
        const auto axes = selected.recipe.axes();
        std::size_t bytes{};
        for (auto key :
             {axes.radial, axes.tangential, axes.linear, axes.normal, axes.facing, axes.drive}) {
            if (!key)
                continue;
            selected.reader.reserveKeyBytes(key->size());
            bytes += key->size(); // Aggregate reservations bound the sum, no overflow.
        }
        if (!selected.scope.context().work.consume(bytes)) {
            selected.issue = Kind::workLimit;
            return nullptr;
        }
        return recipeAxesValue(env, selected.recipe);
    } catch (const Refusal& error) {
        selected.issue = error.status;
        return nullptr;
    }
}
jboolean ChoiceSource::consume(JNIEnv& env, jlong token, jlong credits) {
    auto& selected = view(env, token);
    // Signed negatives exceed every admitted Java grant and latch exhaustion,
    // without fabricating spent credits, even when the callback catches/ignores it.
    return selected.scope.context().work.consume(std::bit_cast<std::uint64_t>(credits));
}
rgn::SteeringRecipeBinding ChoiceSource::acquire(std::size_t branch,
                                                 const rgn::SteeringRecipe& recipe,
                                                 rgn::WorkBudget& work) {
    const auto fail = [](Kind value) { return rgn::SteeringRecipeBinding{value, {}, 0}; };
    const auto before = work.used();
    if (maximumBytes_ < sizeof(CompositionData))
        return fail(Kind::memoryLimit);
    if (!work.consume(1))
        return fail(Kind::workLimit);
    try {
        reader_.reservePayloadBytes(sizeof(CompositionData));
    } catch (const Refusal& refusal) {
        return fail(refusal.status);
    }
    reader_.limitPayloadBytes(maximumBytes_ - sizeof(CompositionData));
    rgn::WorkContext context{work, memory_};
    QueryScope scope(context);
    RecipeView selected(scope, recipe, reader_);
    auto result =
        dispatch_.call(fail(Kind::callbackFailure), [&](JNIEnv& env, jclass type, jobject source) {
            try {
                const auto response = env.CallStaticObjectMethod(
                    type, acquire_, source, static_cast<jlong>(branch), scope.token());
                pending(env);
                if (scope.failure() == ResourceFailure::workLimit)
                    return fail(Kind::workLimit);
                if (selected.issue != Kind::ready)
                    return fail(selected.issue);
                Record output(env, response);
                const auto status =
                    callbackStatus(env,
                                   output.object("status", "Lrgn/support/Status;"),
                                   output.object("issue", "Lrgn/motion/steering/Steering$Issue;"));
                if (status != Kind::ready)
                    return fail(status);
                CompositionData data;
                reader_.composition(
                    output.object("composition",
                                  "Lrgn/motion/steering/Steering$ExtendedComposition;"),
                    data,
                    true);
                if (observationSettings_)
                    applyObservationSettings(data, *observationSettings_);
                else
                    requireCompatible(data, settings_, responseCheck_);
                return recipe.bind(data.value, work);
            } catch (const Refusal& error) {
                return fail(error.status);
            } catch (const TextError& error) {
                return fail(error.failure == TextFailure::workLimit     ? Kind::workLimit
                            : error.failure == TextFailure::memoryLimit ? Kind::memoryLimit
                                                                        : Kind::invalidInput);
            } catch (const rgn::QuotaResource::LimitExceeded&) {
                return fail(Kind::memoryLimit);
            }
        });
    if (selected.issue != Kind::ready) {
        result.status = selected.issue;
        result.composition.reset();
    }
    if (scope.failure() == ResourceFailure::workLimit) {
        result.status = Kind::workLimit;
        result.composition.reset();
    }
    if (result.status == Kind::callbackFailure) {
        auto* call = Call::current();
        if (const auto cause = call->cause()) {
            auto& env = call->environment();
            const auto type = env.FindClass("java/lang/OutOfMemoryError");
            if (type) {
                if (env.IsInstanceOf(cause, type))
                    result.status = Kind::allocationFailure;
                env.DeleteLocalRef(type);
            } else if (env.ExceptionCheck()) {
                // Class lookup must not replace the callback's saved cause.
                env.ExceptionClear();
            }
        }
    }
    result.work = work.used() - before;
    return result;
}
}
using namespace rgn_java::jni;
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_steering_NativeChoiceCallbacks_recipeValue(
    JNIEnv* env, jclass, jlong token) {
    LocalFrame frame(*env, 32);
    auto* call = Call::current();
    if (!frame.valid()) {
        if (call) {
            call->capture(frame);
            call->rethrow();
        }
        return nullptr;
    }
    auto result =
        invokeValue<jobject>(*env, [&] { return steering::ChoiceSource::recipe(*env, token); });
    if (env->ExceptionCheck() && call) {
        call->capture(frame);
        call->rethrow();
        return nullptr;
    }
    return frame.pop(result);
}
JNIEXPORT jboolean JNICALL Java_rgn_internal_jni_motion_steering_NativeChoiceCallbacks_consumeValue(
    JNIEnv* env, jclass, jlong token, jlong credits) {
    return invokeValue<jboolean>(
        *env, [&] { return steering::ChoiceSource::consume(*env, token, credits); });
}

JNIEXPORT jlong JNICALL Java_rgn_internal_jni_motion_steering_NativeChoiceCallbacks_remainingValue(
    JNIEnv* env, jclass, jlong token) {
    auto* scope = QueryScope::find(*env, token);
    if (!scope)
        return 0;
    const auto& work = scope->context().work;
    return work.exhausted() ? 0 : static_cast<jlong>(work.limit() - work.used());
}
