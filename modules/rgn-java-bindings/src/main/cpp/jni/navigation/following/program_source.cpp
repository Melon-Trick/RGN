// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "program_source.h"
#include "../../motion/steering/choice.h"
#include "../../motion/steering/values.h"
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
                             std::size_t keys)
    : dispatch_(env, source, "rgn/internal/jni/navigation/following/NativeFollowingCallbacks", 192),
      settings_(settings), maximumBytes_(bytes), maximumKeys_(keys) {
    frame_ = dispatch_.method(
        env,
        "frame",
        "(Lrgn/internal/jni/navigation/following/NativeFollowing$Source;)Lrgn/support/Revision;");
    acquire_ = dispatch_.method(
        env,
        "acquire",
        "(Lrgn/internal/jni/navigation/following/NativeFollowing$Source;Lrgn/internal/jni/navigation/following/NativeFollowing$Query;J)Lrgn/internal/jni/navigation/following/NativeFollowing$Response;");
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
    // Only six axis keys of the selected recipe are inspected: O(K) UTF-8
    // conversion/work, O(K) returned key storage, O(1) observation records.
    // The fixed snapshot + key payload is preflighted before Java allocation;
    // returned PMR storage uses the remaining cap and the SAME work/upstream.
    // VM/host payloads, allocator metadata and native bind computation excluded.
    const auto axes = recipe.axes();
    std::size_t bytes = sizeof(rgn::MovementObservation) + sizeof(rgn::SteeringEpoch)
                        + sizeof(rgn::Vec3) + sizeof(double) + 2 * sizeof(std::size_t)
                        + sizeof(rgn::SteeringRecipeAxes) + sizeof(settings_)
                        + sizeof(steering::CompositionData);
    if (bytes > maximumBytes_)
        return failure(Kind::memoryLimit);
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
                    steering::recipeAxesValue(env, recipe),
                    profile::steeringValue(env, settings_));
                Record output(env,
                              checked(env,
                                      env.CallStaticObjectMethod(
                                          type, acquire_, source, input, scope.query().token())));
                const auto kind = steering::readDetail(
                    env,
                    output.object("detail",
                                  "Lrgn/internal/jni/motion/steering/NativeRegistry$Detail;"));
                if (kind != Kind::ready)
                    return failure(kind);
                const auto composition =
                    optionalValue(env, output.object("composition", "Ljava/util/Optional;"));
                required(env, composition);
                const auto expected =
                    checked(env, env.FindClass("rgn/motion/steering/Steering$ExtendedComposition"));
                requireInstance(env, composition, expected);
                env.DeleteLocalRef(expected);
                steering::Reader reader(env, context.work, memory, maximumKeys_);
                steering::CompositionData data;
                reader.composition(composition, data);
                if (data.planeResponse
                        != (settings_.plane ? std::optional{settings_.plane->responseTime}
                                            : std::nullopt)
                    || data.rendezvousResponse != settings_.rendezvousResponseTime)
                    return failure(Kind::invalidSettings);
                return rgn::PathSteeringRecipeObservation{
                    recipe.bind(data.value, context.work),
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
