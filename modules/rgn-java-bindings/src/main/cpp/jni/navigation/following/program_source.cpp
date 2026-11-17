// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "program_source.h"
#include "../../motion/steering/choice.h"
#include "../../motion/steering/values.h"
#include "../../motion/steering/detail/recipe_view.h"
#include "../../movement/context.h"
#include "../../movement/values.h"
#include "../../geometry/values.h"
#include "../../support/text.h"
#include "../profile/values.h"
#include <rgn/support/quota_resource.h>
#include <bit>

namespace rgn_java::jni::navigation::following {
using Kind = rgn::SteeringStatus;
ProgramSource::ProgramSource(JNIEnv& env,
                             jobject source,
                             const rgn::SteeringSettings& settings,
                             std::size_t bytes,
                             std::size_t keys,
                             bool publicSource)
    : dispatch_(env, source, "rgn/internal/jni/navigation/following/NativeFollowingCallbacks", 192),
      settings_(settings), maximumBytes_(bytes), maximumKeys_(keys), publicSource_(publicSource) {
    frame_ = dispatch_.method(
        env,
        publicSource ? "publicFrame" : "frame",
        publicSource
            ? "(Lrgn/motion/following/PathFollowing$ProgramSource;)Lrgn/support/Revision;"
            : "(Lrgn/internal/jni/navigation/following/NativeFollowing$Source;)Lrgn/support/Revision;");
    acquire_ = dispatch_.method(
        env,
        publicSource ? "publicAcquire" : "acquire",
        publicSource
            ? "(Lrgn/motion/following/PathFollowing$ProgramSource;Lrgn/internal/jni/navigation/following/NativeFollowing$Query;J)Lrgn/motion/following/PathFollowing$ProgramObservation;"
            : "(Lrgn/internal/jni/navigation/following/NativeFollowing$Source;Lrgn/internal/jni/navigation/following/NativeFollowing$Query;J)Lrgn/internal/jni/navigation/following/NativeFollowing$Response;");
}
rgn::SourceRevision ProgramSource::frame() const noexcept {
    return dispatch_.call(rgn::SourceRevision{}, [&](JNIEnv& env, jclass type, jobject source) {
        return movement::readRevision(
            env, checked(env, env.CallStaticObjectMethod(type, frame_, source)));
    });
}
rgn::PathSteeringRecipeObservation ProgramSource::acquire(const rgn::PathSteeringRecipeQuery& query,
                                                          const rgn::SteeringRecipe& recipe,
                                                          rgn::WorkContext& context) {
    const auto failure = [](Kind kind) {
        return rgn::PathSteeringRecipeObservation{{kind, {}, 0}, {}, {}, 0, {}};
    };
    // Advanced native sources receive the selected six keys eagerly, as before.
    // Public sources borrow the existing RecipeView: O(1) query metadata and
    // O(K) charged key copy only on recipe(), cached once in that Java scope.
    // Fixed metadata is preflighted before Java allocation. The same work/PMR
    // and remaining payload cap apply; VM/host/allocator costs are excluded.
    const auto axes = recipe.axes();
    std::size_t bytes = sizeof(rgn::MovementObservation) + sizeof(rgn::SteeringEpoch)
                        + sizeof(rgn::Vec3) + sizeof(double) + 2 * sizeof(std::size_t)
                        + sizeof(steering::CompositionData);
    if (publicSource_)
        bytes += sizeof(rgn::MovementBody) + sizeof(rgn::SourceRevision) + sizeof(std::uint64_t)
                 + sizeof(rgn::SteeringEpoch);
    else
        bytes += sizeof(rgn::SteeringRecipeAxes) + sizeof(settings_);
    if (bytes > maximumBytes_)
        return failure(Kind::memoryLimit);
    if (!publicSource_)
        for (const auto key :
             {axes.radial, axes.tangential, axes.linear, axes.normal, axes.facing, axes.drive}) {
            if (!key)
                continue;
            if (key->size() > maximumBytes_ - bytes)
                return failure(Kind::memoryLimit);
            bytes += key->size();
        }
    if (!context.work.consume(bytes))
        return failure(Kind::workLimit);
    rgn::QuotaResource memory(maximumBytes_ - bytes, context.memory);
    rgn::WorkContext bounded{context.work, memory};
    movement::ModelScope scope(bounded, nullptr, nullptr);
    const auto* owner = Call::current();
    if (!owner)
        return failure(Kind::callbackFailure);
    steering::Reader reader(owner->environment(), context.work, memory, maximumKeys_);
    std::optional<steering::RecipeView> selected;
    if (publicSource_) {
        reader.limitPayloadBytes(maximumBytes_ - bytes);
        selected.emplace(scope.query(), recipe, reader);
    }
    auto result = dispatch_.call(
        failure(Kind::callbackFailure), [&](JNIEnv& env, jclass type, jobject source) {
            try {
                const auto input = construct(
                    env,
                    "rgn/internal/jni/navigation/following/NativeFollowing$Query",
                    "(Lrgn/movement/Observation;Lrgn/motion/steering/Steering$Epoch;Lrgn/geometry/Vec3;DJJLrgn/motion/steering/SteeringRecipe$Axes;Lrgn/navigation/configuration/NavigationSections$SteeringSettings;)V",
                    movement::observation(env, query.observed),
                    steering::epochValue(env, query.epoch),
                    geometry::vector(env, query.guidePoint),
                    query.duration,
                    static_cast<jlong>(query.phase),
                    static_cast<jlong>(query.branch),
                    publicSource_ ? nullptr : steering::recipeAxesValue(env, recipe),
                    publicSource_ ? nullptr : profile::steeringValue(env, settings_));
                const auto returned = env.CallStaticObjectMethod(
                    type, acquire_, source, input, scope.query().token());
                pending(env);
                if (scope.query().failure() != ResourceFailure::none)
                    return failure(Kind::callbackFailure);
                if (selected && selected->issue != Kind::ready)
                    return failure(selected->issue);
                Record output(env, returned);
                rgn::SteeringRecipeBinding binding;
                if (publicSource_) {
                    Record observation(
                        env,
                        output.object("value",
                                      "Lrgn/motion/steering/SteeringProgram$Observation;"));
                    const auto status = steering::callbackStatus(
                        env,
                        observation.object("status", "Lrgn/support/Status;"),
                        observation.object("issue", "Lrgn/motion/steering/Steering$Issue;"));
                    if (status != Kind::ready)
                        return failure(status);
                    steering::CompositionData data;
                    reader.composition(
                        observation.object("composition",
                                           "Lrgn/motion/steering/Steering$ExtendedComposition;"),
                        data);
                    steering::requireCompatible(data, settings_);
                    binding = recipe.bind(data.value, context.work);
                } else
                    binding = steering::readBinding(
                        env, output, recipe, settings_, context.work, memory, maximumKeys_);
                if (binding.status != Kind::ready)
                    return failure(binding.status);
                return rgn::PathSteeringRecipeObservation{
                    std::move(binding),
                    {std::bit_cast<std::uint64_t>(output.wide("body"))},
                    movement::readRevision(env, output.object("source", "Lrgn/support/Revision;")),
                    std::bit_cast<std::uint64_t>(output.wide("version")),
                    steering::readEpoch(
                        env, output.object("epoch", "Lrgn/motion/steering/Steering$Epoch;"))};
            } catch (const steering::Refusal& error) {
                return failure(error.status);
            } catch (const TextError& error) {
                return failure(error.failure == TextFailure::workLimit     ? Kind::workLimit
                               : error.failure == TextFailure::memoryLimit ? Kind::memoryLimit
                                                                           : Kind::invalidInput);
            } catch (const rgn::QuotaResource::LimitExceeded&) {
                return failure(Kind::memoryLimit);
            } catch (const std::bad_alloc&) {
                return failure(Kind::allocationFailure);
            }
        });
    switch (scope.query().failure()) {
        case ResourceFailure::workLimit:
            result.binding.status = Kind::workLimit;
            break;
        case ResourceFailure::memoryLimit:
            result.binding.status = Kind::memoryLimit;
            break;
        case ResourceFailure::allocationFailure:
            result.binding.status = Kind::allocationFailure;
            break;
        default:
            break;
    }
    return result;
}
}
