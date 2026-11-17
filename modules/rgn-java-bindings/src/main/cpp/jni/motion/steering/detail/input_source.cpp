// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "input_source.h"
#include "../choice.h"
#include "../../../movement/values.h"
#include "../../../navigation/profile/values.h"
#include "../../../support/query_context.h"
#include "../../../support/text.h"
#include <rgn/support/quota_resource.h>
#include <bit>

namespace rgn_java::jni::steering {
InputSource::InputSource(JNIEnv& env,
                         jobject source,
                         rgn::SteeringMovementWorld& world,
                         const rgn::MovementObservation& observed,
                         double duration,
                         const rgn::SteeringSettings& settings,
                         std::size_t bytes,
                         std::size_t keys,
                         std::pmr::memory_resource& memory)
    : dispatch_(env, source, "rgn/internal/jni/motion/steering/NativeInputCallbacks", 192),
      world_(world), observed_(observed), duration_(duration), settings_(settings),
      maximumBytes_(bytes), maximumKeys_(keys), memory_(memory) {
    acquire_ = dispatch_.method(
        env,
        "acquire",
        "(Lrgn/internal/jni/motion/steering/NativeInputs$Source;Lrgn/internal/jni/motion/steering/NativeInputs$Query;J)Lrgn/internal/jni/motion/steering/NativeInputs$Response;");
}
rgn::SteeringRecipeBinding
InputSource::acquire(std::size_t branch, const rgn::SteeringRecipe& recipe, rgn::WorkBudget& work) {
    using Kind = rgn::SteeringStatus;
    const auto fail = [](Kind kind) { return rgn::SteeringRecipeBinding{kind, {}, 0}; };
    // K selected key bytes: O(K) conversion/work, O(K) returned key storage,
    // O(1) observation/recipe metadata. Preflight logical payload BEFORE Java
    // allocation; use the remaining source cap within the SAME owner PMR.
    // VM/host data, allocator metadata and native bind computation excluded.
    std::size_t bytes = sizeof(rgn::MovementObservation) + sizeof(rgn::SteeringEpoch)
                        + sizeof(double) + sizeof(std::size_t) + sizeof(rgn::SteeringRecipeAxes)
                        + sizeof(settings_) + sizeof(CompositionData);
    if (bytes > maximumBytes_)
        return fail(Kind::memoryLimit);
    const auto axes = recipe.axes();
    for (const auto key :
         {axes.radial, axes.tangential, axes.linear, axes.normal, axes.facing, axes.drive}) {
        if (!key)
            continue;
        if (key->size() > maximumBytes_ - bytes)
            return fail(Kind::memoryLimit);
        bytes += key->size();
    }
    if (!work.consume(bytes))
        return fail(Kind::workLimit);
    rgn::QuotaResource memory(maximumBytes_ - bytes, memory_);
    rgn::WorkContext context{work, memory};
    QueryScope scope(context);
    const rgn::SteeringEpoch epoch{world_.steeringFrame(), observed_.time};
    auto result =
        dispatch_.call(fail(Kind::callbackFailure), [&](JNIEnv& env, jclass type, jobject source) {
            try {
                const auto query = construct(
                    env,
                    "rgn/internal/jni/motion/steering/NativeInputs$Query",
                    "(Lrgn/movement/Observation;Lrgn/motion/steering/Steering$Epoch;DJLrgn/motion/steering/SteeringRecipe$Axes;Lrgn/navigation/configuration/NavigationSections$SteeringSettings;)V",
                    movement::observation(env, observed_),
                    epochValue(env, epoch),
                    duration_,
                    static_cast<jlong>(branch),
                    recipeAxesValue(env, recipe),
                    profile::steeringValue(env, settings_));
                const auto response =
                    env.CallStaticObjectMethod(type, acquire_, source, query, scope.token());
                pending(env);
                if (scope.failure() != ResourceFailure::none)
                    return fail(Kind::callbackFailure);
                Record output(env, response);
                auto bound =
                    readBinding(env, output, recipe, settings_, work, memory, maximumKeys_);
                if (bound.status != Kind::ready)
                    return bound;
                if (std::bit_cast<std::uint64_t>(output.wide("body")) != observed_.body.value
                    || movement::readRevision(env,
                                              output.object("source", "Lrgn/support/Revision;"))
                           != observed_.source
                    || std::bit_cast<std::uint64_t>(output.wide("version")) != observed_.version
                    || readEpoch(env,
                                 output.object("epoch", "Lrgn/motion/steering/Steering$Epoch;"))
                           != epoch)
                    return fail(Kind::staleTarget);
                return bound;
            } catch (const Refusal& error) {
                return fail(error.status);
            } catch (const TextError& error) {
                return fail(error.failure == TextFailure::workLimit     ? Kind::workLimit
                            : error.failure == TextFailure::memoryLimit ? Kind::memoryLimit
                                                                        : Kind::invalidInput);
            } catch (const rgn::QuotaResource::LimitExceeded&) {
                return fail(Kind::memoryLimit);
            } catch (const std::bad_alloc&) {
                return fail(Kind::allocationFailure);
            }
        });
    // A latched scope refusal supersedes the decoded result. Keep the observed
    // work and release any composition carried by this local result in O(1).
    switch (scope.failure()) {
        case ResourceFailure::workLimit:
            result.status = Kind::workLimit;
            break;
        case ResourceFailure::memoryLimit:
            result.status = Kind::memoryLimit;
            break;
        case ResourceFailure::allocationFailure:
            result.status = Kind::allocationFailure;
            break;
        case ResourceFailure::none:
            return result;
    }
    result.composition.reset();
    return result;
}
}
