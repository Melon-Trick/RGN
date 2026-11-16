// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "world.h"
#include "trajectory.h"
#include "values.h"
#include "../geometry/values.h"
#include <bit>
#include <algorithm>

namespace rgn_java::jni::movement {
using rgn::MovementStatus;
namespace {
template <class Contract>
class Adapter : public Contract {
public:
    explicit Adapter(World& owner) : owner_(owner) {}
    rgn::SourceRevision revision() const noexcept override {
        return owner_.revision();
    }
    rgn::Vec3 gravity() const noexcept override {
        return owner_.gravity();
    }
    bool samplesPose() const noexcept override {
        return owner_.samplesPose();
    }
    rgn::MovementPoseSample samplePose(rgn::SourceRevision model,
                                       const rgn::MovementRequest& request,
                                       double time,
                                       rgn::WorkContext& work) override {
        return owner_.samplePose(model, request, time, work);
    }
    rgn::MovementBodyCheck validate(const rgn::MovementCandidate& candidate,
                                    rgn::MovementTrajectory& trajectory,
                                    rgn::WorkContext& work) override {
        return owner_.validate(candidate, trajectory, work);
    }

protected:
    World& owner_;
};
template <class Contract>
class SteeringAdapter : public Adapter<Contract> {
public:
    using Adapter<Contract>::Adapter;
    rgn::SourceRevision steeringFrame() const noexcept override {
        const auto frame = this->owner_.capabilities()->frame();
        if (!frame.identity || !frame.revision)
            this->owner_.accept(MovementStatus::invalidInput);
        return frame;
    }
    rgn::MovementEndpointResult resolveSteering(const rgn::SteeringLocomotionInput& input,
                                                rgn::WorkContext& context) override {
        auto result = this->owner_.capabilities()->resolve(input, nullptr, context);
        result.status = this->owner_.accept(result.status);
        return result;
    }
    rgn::MovementBodyCheck validateSteering(const rgn::SteeringLocomotionInput& input,
                                            const rgn::MovementCandidate& candidate,
                                            rgn::MovementTrajectory& trajectory,
                                            rgn::WorkContext& work) override {
        return this->owner_.accept(
            this->owner_.capabilities()->validate(input, candidate, trajectory, work, false));
    }
    rgn::MovementEndpointResult resolveCoasting(const rgn::SteeringLocomotionInput& input,
                                                const rgn::MovementModel& model,
                                                rgn::WorkContext& context) override {
        auto result = this->owner_.capabilities()->resolve(input, &model, context);
        result.status = this->owner_.accept(result.status);
        return result;
    }
    rgn::MovementBodyCheck validateCoasting(const rgn::SteeringLocomotionInput& input,
                                            const rgn::MovementCandidate& candidate,
                                            rgn::MovementTrajectory& trajectory,
                                            rgn::WorkContext& work) override {
        return this->owner_.accept(
            this->owner_.capabilities()->validate(input, candidate, trajectory, work, true));
    }
    rgn::MovementStatus validateSteeringBoundary(const rgn::SteeringLocomotionInput& input,
                                                 const rgn::MovementCandidate& candidate,
                                                 rgn::MovementTrajectory& trajectory,
                                                 rgn::SourceRevision permit,
                                                 rgn::WorkContext& context) override {
        return this->owner_.accept(
            this->owner_.capabilities()->boundary(input, candidate, trajectory, permit, context));
    }
};
class FollowingAdapter final : public SteeringAdapter<rgn::SteeringFollowingWorld> {
public:
    using SteeringAdapter::SteeringAdapter;
    rgn::PathSteeringObservationResult observeSteering(const rgn::MovementObservation& observed,
                                                       rgn::WorkContext& work) override {
        auto result = owner_.capabilities()->observe(observed, work);
        result.status = owner_.accept(result.status);
        return result;
    }
};
}
World::~World() = default;
std::size_t World::metadataBytes() noexcept {
    return sizeof(Metadata);
}
std::size_t World::controlBytes() noexcept {
    return sizeof(World)
           + std::max({sizeof(Adapter<rgn::MovementWorld>),
                       sizeof(SteeringAdapter<rgn::SteeringMovementWorld>),
                       sizeof(FollowingAdapter)});
}
std::shared_ptr<rgn::MovementWorld> shareWorld(const std::shared_ptr<World>& world) {
    // O(1) alias ownership: the same callbacks/observers pin the exact interface.
    // No geometry/host copies, second world state or callbacks during retirement.
    return {world, &world->value()};
}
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
    const auto capabilities = dispatch_.method(
        env,
        "worldCapabilities",
        "(Lrgn/movement/MovementWorld;)Lrgn/internal/jni/movement/NativeWorldBindings$Definition;");
    auto definition = dispatch_.call(
        std::optional<GlobalReference>{}, [&](JNIEnv& current, jclass type, jobject callback) {
            const auto object = current.CallStaticObjectMethod(type, capabilities, callback);
            pending(current);
            return object ? std::optional<GlobalReference>{std::in_place, current, object}
                          : std::nullopt;
        });
    if (definition)
        capabilities_.emplace(env, definition->get());
    if (!capabilities_)
        value_ = std::make_unique<Adapter<rgn::MovementWorld>>(*this);
    else if (capabilities_->following())
        value_ = std::make_unique<FollowingAdapter>(*this);
    else
        value_ = std::make_unique<SteeringAdapter<rgn::SteeringMovementWorld>>(*this);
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
    const auto status = outcome(MovementStatus::ready);
    if (status != MovementStatus::ready)
        return {status, {}, {}, value.sourceRevision()};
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
