// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "world.h"
#include "trajectory.h"
#include "values.h"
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
class FollowingAdapter : public SteeringAdapter<rgn::SteeringFollowingWorld> {
public:
    using SteeringAdapter::SteeringAdapter;
    rgn::PathSteeringObservationResult observeSteering(const rgn::MovementObservation& observed,
                                                       rgn::WorkContext& work) override {
        auto result = owner_.capabilities()->observe(observed, work);
        result.status = owner_.accept(result.status);
        return result;
    }
};
template <class Base>
class ClearanceAdapter final : public Base, public rgn::MovementRouteClearanceProvider {
public:
    using Base::Base;
    rgn::MovementRouteClearance clearance(const rgn::MovementCandidate& candidate,
                                          rgn::MovementTrajectory& trajectory,
                                          rgn::WorkContext& context) override {
        return this->owner_.clearance(candidate, trajectory, context);
    }
};
template <class Base>
std::unique_ptr<rgn::MovementWorld> adapt(World& world, bool hasClearance) {
    if (hasClearance)
        return std::make_unique<ClearanceAdapter<Base>>(world);
    return std::make_unique<Base>(world);
}
}
World::~World() = default;
std::size_t World::metadataBytes() noexcept {
    return sizeof(Metadata);
}
std::size_t World::controlBytes() noexcept {
    return sizeof(World)
           + std::max({sizeof(ClearanceAdapter<Adapter<rgn::MovementWorld>>),
                       sizeof(ClearanceAdapter<SteeringAdapter<rgn::SteeringMovementWorld>>),
                       sizeof(ClearanceAdapter<FollowingAdapter>)});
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
    const auto clearance =
        dispatch_.method(env,
                         "worldRouteClearanceProvider",
                         "(Lrgn/movement/MovementWorld;)Lrgn/movement/CorridorClearance;");
    auto clearanceProvider = dispatch_.call(
        std::optional<GlobalReference>{}, [&](JNIEnv& current, jclass type, jobject callback) {
            const auto object = current.CallStaticObjectMethod(type, clearance, callback);
            pending(current);
            return object ? std::optional<GlobalReference>{std::in_place, current, object}
                          : std::nullopt;
        });
    if (clearanceProvider) {
        clearance_.emplace(std::move(*clearanceProvider));
        measure_ = dispatch_.method(
            env,
            "worldRouteClearance",
            "(Lrgn/movement/CorridorClearance;Lrgn/movement/MovementModel$Candidate;J)Lrgn/movement/CorridorClearance$Measurement;");
    }
    if (!capabilities_)
        value_ = adapt<Adapter<rgn::MovementWorld>>(*this, clearance_.has_value());
    else if (capabilities_->following())
        value_ = adapt<FollowingAdapter>(*this, clearance_.has_value());
    else
        value_ = adapt<SteeringAdapter<rgn::SteeringMovementWorld>>(*this, clearance_.has_value());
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
            // O(1) time and space. Resolve seven IDs once per World instead
            // of seven symbolic lookups and three class queries per poll.
            // Always read both live values, even on a revision-only poll.
            const auto value = checked(env, env.CallStaticObjectMethod(type, metadata_, callback));
            if (!fields_.source) {
                Record fields(env, value);
                fields_ = {fields.field("source", "Lrgn/support/Revision;"),
                           fields.field("gravity", "Lrgn/geometry/Vec3;"),
                           {},
                           {}};
            }
            const auto source = env.GetObjectField(value, fields_.source);
            pending(env);
            const auto revision = fields_.revision.read(env, source);
            const auto gravity = env.GetObjectField(value, fields_.gravity);
            pending(env);
            return std::optional{Metadata{revision, fields_.vector.read(env, gravity)}};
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
                return jobject{};
            return env.CallStaticObjectMethod(
                type,
                sample_,
                pose_->get(),
                movement::revision(env, model),
                request(env, input),
                elapsed,
                static_cast<jlong>(context.work.limit() - context.work.used()));
        },
        [&](JNIEnv& env, jobject value) {
            Record output(env, value);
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
    auto result = detail::scopedCallback(
        dispatch_,
        scope,
        rgn::MovementBodyCheck{MovementStatus::callbackFailure, {}, {}, value.sourceRevision()},
        [&](JNIEnv& env, jclass type, jobject callback, jlong token) {
            return env.CallStaticObjectMethod(
                type, validate_, callback, candidate(env, value), token);
        },
        [](JNIEnv& env, jobject result) { return bodyCheck(env, result); });
    lastCheck_ = result;
    result.status = scope.outcome(outcome(result.status));
    latch(result.status);
    return result;
}
rgn::MovementRouteClearance World::clearance(const rgn::MovementCandidate& value,
                                             rgn::MovementTrajectory& trajectory,
                                             rgn::WorkContext& context) {
    using SourceStatus = rgn::SearchSourceStatus;
    if (const auto status = outcome(MovementStatus::ready); status != MovementStatus::ready)
        return {rgn::movementSourceStatus(status)};
    if (!context.work.consume(1))
        return {SourceStatus::workLimit};
    struct Measurement {
        MovementStatus status;
        double distance{};
    };
    // Fixed codec and one callback frame per scored phase, O(1) work/space
    // excluding VM/host work and trajectory queries charged to the same grant.
    TrajectoryScope scope(trajectory, value, context);
    const auto measured = detail::scopedCallback(
        dispatch_,
        scope,
        Measurement{MovementStatus::callbackFailure},
        [&](JNIEnv& env, jclass type, jobject, jlong token) {
            return env.CallStaticObjectMethod(
                type, measure_, clearance_->get(), candidate(env, value), token);
        },
        [](JNIEnv& env, jobject result) {
            Record output(env, result);
            return Measurement{
                movementStatus(env, output.object("detail", "Lrgn/movement/MovementStatus;")),
                output.number("distance")};
        });
    const auto status = accept(measured.status);
    return {rgn::movementSourceStatus(status), measured.distance};
}
}
