// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "world.h"
#include "trajectory.h"
#include "values.h"
#include "../geometry/values.h"
#include <bit>

namespace rgn_java::jni::movement {
using rgn::MovementStatus;
World::World(JNIEnv& env, jobject value) : dispatch_(env, value) {
    metadata_ =
        dispatch_.method(env,
                         "worldMetadata",
                         "(Lrgn/movement/MovementWorld;)Lrgn/movement/MovementWorld$Metadata;");
    validate_ = dispatch_.method(
        env,
        "worldValidate",
        "(Lrgn/movement/MovementWorld;Lrgn/movement/MovementModel$Candidate;J)Lrgn/movement/MovementWorld$Check;");
    sample_ = dispatch_.method(
        env,
        "worldPose",
        "(Lrgn/motion/following/OrientedFollowing$PoseSampler;Lrgn/support/Revision;Lrgn/movement/MovementModel$Request;DJ)Lrgn/motion/following/OrientedFollowing$PoseSample;");
    const auto provider = dispatch_.method(
        env,
        "worldPoseProvider",
        "(Lrgn/movement/MovementWorld;)Lrgn/motion/following/OrientedFollowing$PoseSampler;");
    auto selected = dispatch_.call(
        std::optional<GlobalReference>{}, [&](JNIEnv& current, jclass type, jobject callback) {
            auto result = current.CallStaticObjectMethod(type, provider, callback);
            pending(current);
            return result ? std::optional<GlobalReference>{std::in_place, current, result}
                          : std::nullopt;
        });
    if (selected)
        pose_.emplace(std::move(*selected));
}
void World::reset() noexcept {
    failure_ = MovementStatus::ready;
    lastCheck_.reset();
}
void World::latch(MovementStatus status) const noexcept {
    if (failure_ == MovementStatus::ready && status != MovementStatus::ready
        && status != MovementStatus::refused && status != MovementStatus::unsupported)
        failure_ = status;
}
MovementStatus World::outcome(MovementStatus status) const noexcept {
    if (status == MovementStatus::workLimit || status == MovementStatus::memoryLimit
        || status == MovementStatus::allocationFailure)
        return status;
    if (Call::current() && Call::current()->failed())
        return MovementStatus::callbackFailure;
    return failure_ == MovementStatus::ready ? status : failure_;
}
std::optional<World::Metadata> World::inspect() const noexcept {
    auto result =
        dispatch_.call(std::optional<Metadata>{}, [&](JNIEnv& env, jclass type, jobject callback) {
            Record value(env, checked(env, env.CallStaticObjectMethod(type, metadata_, callback)));
            return std::optional{
                Metadata{readRevision(env, value.object("source", "Lrgn/support/Revision;")),
                         geometry::vector(env, value.object("gravity", "Lrgn/geometry/Vec3;"))}};
        });
    if (!result)
        latch(MovementStatus::callbackFailure);
    else if (!result->source.identity || !result->source.revision || !result->gravity.finite()) {
        latch(MovementStatus::invalidInput);
        result.reset();
    }
    return result;
}
rgn::SourceRevision World::revision() const noexcept {
    const auto value = inspect();
    return value ? value->source : rgn::SourceRevision{};
}
rgn::Vec3 World::gravity() const noexcept {
    const auto value = inspect();
    return value ? value->gravity : rgn::Vec3{};
}
rgn::MovementPoseSample World::samplePose(rgn::SourceRevision model,
                                          const rgn::MovementRequest& input,
                                          double elapsed,
                                          rgn::WorkContext& context) {
    if (!pose_)
        return {MovementStatus::unsupported, {}};
    const auto result = dispatch_.scoped(
        context,
        nullptr,
        nullptr,
        rgn::MovementPoseSample{MovementStatus::callbackFailure, {}},
        [&](JNIEnv& env, jclass type, jobject, jlong) {
            if (!context.work.consume(1))
                return rgn::MovementPoseSample{MovementStatus::workLimit, {}};
            Record output(
                env,
                checked(env,
                        env.CallStaticObjectMethod(
                            type,
                            sample_,
                            pose_->get(),
                            movement::revision(env, model),
                            request(env, input),
                            elapsed,
                            static_cast<jlong>(context.work.limit() - context.work.used()))));
            const auto used = output.wide("work");
            if (used < 0)
                return rgn::MovementPoseSample{MovementStatus::invalidInput, {}};
            if (!context.work.consume(static_cast<std::uint64_t>(used)))
                return rgn::MovementPoseSample{MovementStatus::workLimit, {}};
            const auto detail =
                callbackStatus(env, output.object("status", "Lrgn/support/Status;")).status;
            return rgn::MovementPoseSample{detail,
                                           std::bit_cast<std::uint64_t>(output.wide("hostState"))};
        });
    latch(result.status);
    return {outcome(result.status), result.hostState};
}
rgn::MovementBodyCheck World::validate(const rgn::MovementCandidate& value,
                                       rgn::MovementTrajectory& trajectory,
                                       rgn::WorkContext& context) {
    if (!context.work.consume(1))
        return {MovementStatus::workLimit, {}, {}, value.sourceRevision()};
    TrajectoryScope scope(trajectory, value, context);
    auto result = dispatch_.call(
        rgn::MovementBodyCheck{MovementStatus::callbackFailure, {}, {}, value.sourceRevision()},
        [&](JNIEnv& env, jclass type, jobject callback) {
            return bodyCheck(
                env,
                checked(
                    env,
                    env.CallStaticObjectMethod(
                        type, validate_, callback, candidate(env, value), scope.query().token())));
        });
    lastCheck_ = result;
    result.status = scope.outcome(outcome(result.status));
    latch(result.status);
    return result;
}
}
