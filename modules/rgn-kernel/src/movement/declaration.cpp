// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/movement/movement_builder.h>
#include "cubic_motion.h"
#include "declaration.h"
#include <rgn/support/shared_resource_allocator.h>
#include <cmath>
#include <limits>
#include <utility>

namespace rgn {
namespace {
bool nonnegative(double value) {
    return std::isfinite(value) && value >= 0;
}
bool valid(MovementInterval range) {
    return !std::isnan(range.minimum) && !std::isnan(range.maximum)
           && range.minimum != std::numeric_limits<double>::infinity()
           && range.maximum != -std::numeric_limits<double>::infinity()
           && range.minimum <= range.maximum;
}
bool contains(MovementInterval range, double value) {
    return value >= range.minimum && value <= range.maximum;
}
bool valid(const MovementDescription& d) {
    const auto& l = d.limits;
    const auto& o = d.objective;
    if (!nonnegative(l.maximumSpeed) || !nonnegative(l.maximumAcceleration)
        || !nonnegative(l.maximumRange) || !std::isfinite(l.maximumDuration)
        || l.maximumDuration <= 0 || !nonnegative(o.costPerSecond) || !nonnegative(o.fixedCost))
        return false;
    if (d.metric != MovementMetric::spatial && d.metric != MovementMetric::gravityPlane)
        return false;
    if (d.endpoints != EndpointSupport::any && d.endpoints != EndpointSupport::required
        && d.endpoints != EndpointSupport::forbidden)
        return false;
    if (d.contact != MovementContact::continuousSupport
        && d.contact != MovementContact::endpointSupport
        && d.contact != MovementContact::takeoffAndLanding)
        return false;
    if (d.contact != MovementContact::endpointSupport && d.endpoints != EndpointSupport::required)
        return false;
    if (d.maximumControlAcceleration && !nonnegative(*d.maximumControlAcceleration))
        return false;
    if (d.velocityTransfer) {
        const auto& t = *d.velocityTransfer;
        if (!valid(t.departureVelocity) || !valid(t.arrivalVelocity) || !valid(t.initialChange)
            || !valid(t.terminalChange))
            return false;
    }
    return true;
}
class Interpreter : public MovementModel {
public:
    Interpreter(MovementDescription description, SourceRevision revision)
        : description_(description), revision_(revision) {}
    SourceRevision revision() const noexcept override {
        return revision_;
    }
    bool permitsRetarget(const MovementCandidate& active,
                         double elapsed,
                         const MovementCandidate& replacement) const noexcept override {
        const auto& a = active.request();
        const auto& b = replacement.request();
        const auto& x = active.program();
        const auto& y = replacement.program();
        return !description_.poseFromWorld && !description_.velocityTransfer
               && active.modelRevision() == revision_ && replacement.modelRevision() == revision_
               && active.sourceRevision() == replacement.sourceRevision() && std::isfinite(elapsed)
               && elapsed >= 0 && elapsed < a.duration && b.duration == a.duration - elapsed
               && a.body.value == b.body.value && a.terminal == b.terminal
               && a.initial.support == a.terminal.support && b.initial.support == a.terminal.support
               && a.initial.hostState == a.terminal.hostState
               && b.initial.hostState == a.terminal.hostState && x.initialVelocityChange == Vec3{}
               && x.terminalVelocityChange == Vec3{} && y.initialVelocityChange == Vec3{}
               && y.terminalVelocityChange == Vec3{}
               && x.contact != MovementContact::takeoffAndLanding && x.contact == y.contact
               && x.priority == y.priority && x.extension == 0 && y.extension == 0;
    }
    std::optional<MovementCubicReference>
    cubicReference(const MovementCandidate& candidate) const noexcept override {
        const auto controls = movement_detail::controls(candidate.request(), candidate.program());
        return controls ? std::optional{MovementCubicReference{*controls}} : std::nullopt;
    }
    MovementPrediction
    predict(const MovementRequest& r, Vec3 gravity, WorkContext& context) const override {
        return predictReference(r, gravity, context, description_.poseFromWorld);
    }

protected:
    MovementPrediction predictReference(const MovementRequest& r,
                                        Vec3 gravity,
                                        WorkContext& context,
                                        bool changingPose) const {
        const auto& d = description_;
        const auto& l = d.limits;
        MovementProgram p{{},
                          {},
                          d.objective.fixedCost + d.objective.costPerSecond * r.duration,
                          d.objective.priority,
                          d.contact,
                          0};
        const auto refused = [&](MovementRefusal why) {
            return MovementPrediction{MovementStatus::refused, why, p};
        };
        const auto failed = [&](MovementStatus status) {
            return MovementPrediction{status, MovementRefusal::none, p};
        };
        if (!context.work.consume(1))
            return failed(MovementStatus::workLimit);
        if (r.duration > l.maximumDuration)
            return refused(MovementRefusal::duration);
        if ((d.endpoints == EndpointSupport::required
             && (!r.initial.support || !r.terminal.support))
            || (d.endpoints == EndpointSupport::forbidden
                && (r.initial.support || r.terminal.support)))
            return refused(MovementRefusal::support);
        if (!changingPose && r.initial.hostState != r.terminal.hostState)
            return {MovementStatus::unsupported, MovementRefusal::capability, p};
        Vec3 up{};
        if (d.velocityTransfer || d.metric == MovementMetric::gravityPlane) {
            if (!gravity.finite())
                return failed(MovementStatus::numericRange);
            const auto direction = gravity.unit();
            if (!direction)
                return {MovementStatus::unsupported, MovementRefusal::capability, p};
            up = *direction * (-1);
        }
        const auto delta = r.terminal.position - r.initial.position;
        if (d.velocityTransfer) {
            const auto g = gravity.length(), height = dot(delta, up);
            const auto departure = height / r.duration + .5 * g * r.duration,
                       arrival = height / r.duration - .5 * g * r.duration;
            const auto initialChange = departure - dot(r.initial.velocity, up),
                       terminalChange = dot(r.terminal.velocity, up) - arrival;
            if (!std::isfinite(departure) || !std::isfinite(arrival)
                || !std::isfinite(initialChange) || !std::isfinite(terminalChange))
                return failed(MovementStatus::numericRange);
            const auto& t = *d.velocityTransfer;
            if (!contains(t.departureVelocity, departure)
                || !contains(t.initialChange, initialChange))
                return refused(MovementRefusal::launch);
            if (!contains(t.arrivalVelocity, arrival)
                || !contains(t.terminalChange, terminalChange))
                return refused(MovementRefusal::landing);
            p.initialVelocityChange = up * initialChange;
            p.terminalVelocityChange = up * terminalChange;
        }
        const auto projection = d.metric == MovementMetric::gravityPlane ? up : Vec3{};
        const auto range =
            (projection == Vec3{} ? delta : delta - projection * dot(delta, projection)).length();
        if (!std::isfinite(range))
            return failed(MovementStatus::numericRange);
        if (range > l.maximumRange)
            return refused(MovementRefusal::range);
        const auto c = movement_detail::controls(r, p);
        if (!c)
            return failed(MovementStatus::numericRange);
        // Fixed descriptor/three-dimensional cubic: O(1) prediction time/scratch,
        // no per-candidate allocation. Compose constraints over the SAME curve;
        // derivative boxes conservatively bound its entire duration. Host body,
        // callback/allocator costs and retained model control are excluded.
        const auto speed = movement_detail::velocityBound(*c, r.duration, projection),
                   acceleration = movement_detail::accelerationBound(*c, r.duration, projection);
        if (!std::isfinite(speed) || !std::isfinite(acceleration))
            return failed(MovementStatus::numericRange);
        if (speed > l.maximumSpeed)
            return refused(MovementRefusal::velocity);
        if (acceleration > l.maximumAcceleration)
            return refused(MovementRefusal::acceleration);
        if (d.maximumControlAcceleration) {
            if (!gravity.finite())
                return failed(MovementStatus::numericRange);
            const auto required = movement_detail::accelerationBound(*c, r.duration, {}, gravity);
            if (!std::isfinite(required))
                return failed(MovementStatus::numericRange);
            if (required > *d.maximumControlAcceleration)
                return refused(MovementRefusal::acceleration);
        }
        return {MovementStatus::ready, MovementRefusal::none, p};
    }

    MovementSampleResult samplePose(const MovementCandidate& candidate,
                                    double time,
                                    WorkContext& work,
                                    const auto& sampler) const {
        auto reference = movement_detail::sampleCubic(candidate, time, work);
        const auto& request = candidate.request();
        if (reference.status != MovementStatus::ready
            || request.initial.hostState == request.terminal.hostState)
            return reference;
        // Fixed-size pose query. O(1) dispatch time and scratch, no retained
        // samples. The external program charges its own work to the attempt.
        if (!work.work.consume(1))
            return {MovementStatus::workLimit, {}};
        const auto pose = sampler(revision(), request, time, work);
        if (pose.status != MovementStatus::ready)
            return {pose.status, {}};
        reference.sample.hostState = pose.hostState;
        return reference;
    }

public:
    MovementSampleResult
    sample(const MovementCandidate& c, double t, WorkContext& context) const override {
        if (description_.poseFromWorld
            && c.request().initial.hostState != c.request().terminal.hostState)
            return {MovementStatus::unsupported, {}};
        return movement_detail::sampleCubic(c, t, context);
    }
    MovementSampleResult sampleInWorld(const MovementCandidate& candidate,
                                       double time,
                                       MovementWorld& world,
                                       WorkContext& context) const override {
        if (!description_.poseFromWorld)
            return movement_detail::sampleCubic(candidate, time, context);
        return samplePose(
            candidate,
            time,
            context,
            [&](SourceRevision model,
                const MovementRequest& request,
                double elapsed,
                WorkContext& work) { return world.samplePose(model, request, elapsed, work); });
    }
    MovementBoundsResult
    bounds(const MovementCandidate& c, double a, double b, WorkContext& context) const override {
        return movement_detail::boundCubic(c, a, b, context);
    }

private:
    MovementDescription description_;
    SourceRevision revision_;
};

class PoseInterpreter final : public Interpreter {
public:
    PoseInterpreter(MovementDescription description,
                    SourceRevision revision,
                    std::shared_ptr<const MovementPoseSampler> pose)
        : Interpreter(description, revision), pose_(std::move(pose)) {}
    bool permitsRetarget(const MovementCandidate&,
                         double,
                         const MovementCandidate&) const noexcept override {
        return false;
    }

    MovementPrediction
    predict(const MovementRequest& request, Vec3 gravity, WorkContext& work) const override {
        return predictReference(request, gravity, work, true);
    }

    MovementSampleResult
    sample(const MovementCandidate& candidate, double time, WorkContext& work) const override {
        return samplePose(
            candidate,
            time,
            work,
            [&](SourceRevision model,
                const MovementRequest& request,
                double elapsed,
                WorkContext& context) { return pose_->sample(model, request, elapsed, context); });
    }
    MovementSampleResult sampleInWorld(const MovementCandidate& candidate,
                                       double time,
                                       MovementWorld&,
                                       WorkContext& work) const override {
        return sample(candidate, time, work);
    }

private:
    std::shared_ptr<const MovementPoseSampler> pose_;
};
// Fixed-size model: O(1) construction time and retained native bytes, excluding
// allocator/refcount work and pre-existing sampler/host storage. Both the model
// and shared control are allocated through the SAME supplied allocator; an
// owned-resource allocator also survives the final weak model reference.
template <class Allocator>
std::shared_ptr<const MovementModel>
allocateInterpreter(const MovementDescription& description,
                    SourceRevision revision,
                    std::shared_ptr<const MovementPoseSampler> pose,
                    const Allocator& allocator) {
    if (pose)
        return std::allocate_shared<PoseInterpreter>(
            allocator, description, revision, std::move(pose));
    return std::allocate_shared<Interpreter>(allocator, description, revision);
}
} // namespace
MovementBuilder::MovementBuilder(const MovementDescription& d) noexcept {
    kinematics(d.limits, d.metric)
        .objective(d.objective)
        .contacts(d.contact, d.endpoints)
        .velocityTransfer(d.velocityTransfer)
        .controlAcceleration(d.maximumControlAcceleration)
        .poseFromWorld(d.poseFromWorld);
}
MovementBuilder& MovementBuilder::kinematics(MovementLimits limits,
                                             MovementMetric metric) noexcept {
    limits_ = limits;
    metric_ = metric;
    return *this;
}
MovementBuilder& MovementBuilder::objective(MovementObjective objective) noexcept {
    objective_ = objective;
    return *this;
}
MovementBuilder& MovementBuilder::contacts(MovementContact contact,
                                           EndpointSupport endpoints) noexcept {
    contact_ = contact;
    endpoints_ = endpoints;
    return *this;
}
MovementBuilder&
MovementBuilder::velocityTransfer(std::optional<GravityTransfer> transfer) noexcept {
    transfer_ = transfer;
    transferSelected_ = true;
    return *this;
}
MovementBuilder& MovementBuilder::controlAcceleration(std::optional<double> control) noexcept {
    control_ = control;
    controlSelected_ = true;
    return *this;
}
std::optional<MovementDescription> MovementBuilder::description() const noexcept {
    if (!limits_ || !metric_ || !objective_ || !contact_ || !endpoints_ || !transferSelected_
        || !controlSelected_)
        return {};
    const MovementDescription d{*limits_,
                                *metric_,
                                *objective_,
                                *contact_,
                                *endpoints_,
                                transfer_,
                                control_,
                                poseFromWorld_};
    return valid(d) ? std::optional{d} : std::nullopt;
}
MovementBuilder& MovementBuilder::poseFromWorld(bool enabled) noexcept {
    poseFromWorld_ = enabled;
    return *this;
}
MovementCreation MovementBuilder::build(SourceRevision revision) const noexcept {
    return build(revision, {});
}
MovementCreation
MovementBuilder::build(SourceRevision revision,
                       std::shared_ptr<const MovementPoseSampler> pose) const noexcept {
    const auto d = description();
    if (!d || (pose && d->poseFromWorld))
        return {MovementStatus::invalidSettings, {}};
    try {
        return {MovementStatus::ready,
                allocateInterpreter(*d, revision, std::move(pose), std::allocator<Interpreter>{})};
    } catch (const std::bad_alloc&) {
        return {MovementStatus::allocationFailure, {}};
    }
}
MovementCreation
MovementBuilder::build(SourceRevision revision,
                       std::shared_ptr<const MovementPoseSampler> pose,
                       std::shared_ptr<std::pmr::memory_resource> memory) const noexcept {
    const auto d = description();
    if (!memory || !d || (pose && d->poseFromWorld))
        return {MovementStatus::invalidSettings, {}};
    try {
        return {MovementStatus::ready,
                allocateInterpreter(*d,
                                    revision,
                                    std::move(pose),
                                    SharedResourceAllocator<Interpreter>(std::move(memory)))};
    } catch (const QuotaResource::LimitExceeded&) {
        return {MovementStatus::memoryLimit, {}};
    } catch (...) {
        // Only allocation can throw here: immutable scalar construction and
        // shared_ptr moves do not call the sampler. Preserve noexcept even for
        // a custom upstream that throws a non-bad_alloc exception.
        return {MovementStatus::allocationFailure, {}};
    }
}
std::shared_ptr<const MovementModel>
movement_detail::allocateDeclaration(const MovementDescription& description,
                                     SourceRevision revision,
                                     const std::shared_ptr<QuotaResource>& memory) {
    return allocateInterpreter(
        description, revision, {}, SharedResourceAllocator<Interpreter>(memory));
}
} // namespace rgn
