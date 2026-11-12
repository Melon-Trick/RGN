// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "host_movement.h"
#include "movement/model.h"
#include "movement/wire.h"
#include "plan.h"
#include "search_query.h"
#include <rgn/support/quota_resource.h>
#include <cmath>
#include <utility>
#include <algorithm>
#include <limits>

namespace {
using namespace rgn;
using namespace rgn_java;

struct ModelScope;
thread_local ModelScope* activeModel{};
struct ModelScope {
    search_wire::SourceScope callback;
    MovementWorld* world;
    const MovementCandidate* candidate;
    ModelScope* previous;
    ModelScope(WorkContext& context,
               MovementWorld* world = nullptr,
               const MovementCandidate* candidate = nullptr)
        : callback(context), world(world), candidate(candidate),
          previous(std::exchange(activeModel, this)) {}
    ~ModelScope() {
        activeModel = previous;
    }
    static ModelScope* find(uint64_t token) noexcept {
        return activeModel && search_wire::sourceScope(token) == &activeModel->callback
                   ? activeModel
                   : nullptr;
    }
    RgnStatus outcome(RgnStatus status) const noexcept {
        const auto failure = wire(callback.status(SearchSourceStatus::ready));
        return failure == rgnReady ? status : failure;
    }
    void latch(RgnStatus status) noexcept {
        if (callback.failure != SearchSourceStatus::ready)
            return;
        switch (status) {
            case rgnWorkLimit:
            case rgnMemoryLimit:
            case rgnAllocationFailure:
            case rgnNumericRange:
            case rgnStale:
            case rgnInvalid:
            case rgnCallbackFailure:
            case rgnMissingData:
                callback.failure = search_wire::callbackCode(status);
                break;
            default:
                break;
        }
    }
};
struct ModelQueryGuard {
    search_wire::SourceScope& scope;
    bool active;
    explicit ModelQueryGuard(ModelScope& model)
        : scope(model.callback), active(std::exchange(scope.callbackActive, false)) {}
    ~ModelQueryGuard() {
        scope.callbackActive = active;
    }
};
template <class Read>
RgnStatus worldQuery(ModelScope& scope, Read&& read) noexcept {
    if (!scope.world || !scope.candidate)
        return rgnUnsupported;
    const ModelQueryGuard guard(scope);
    RgnStatus status{};
    try {
        const auto source = scope.candidate->sourceRevision();
        if (scope.world->revision() != source)
            status = rgnStale;
        else {
            status = read(*scope.world, *scope.candidate, scope.callback.context);
            if (scope.world->revision() != source)
                status = rgnStale;
        }
    } catch (const QuotaResource::LimitExceeded&) {
        status = rgnMemoryLimit;
    } catch (const std::bad_alloc&) {
        status = rgnAllocationFailure;
    } catch (...) {
        status = rgnCallbackFailure;
    }
    scope.latch(status);
    return scope.outcome(status);
}
class HostMovement final : public MovementModel {
public:
    explicit HostMovement(RgnHostMovementDefinition definition) noexcept
        : definition_(definition) {}

    RgnStatus borrowCallbacks() const noexcept {
        if (owner_ != std::this_thread::get_id())
            return rgnWrongThread;
        if (!definition_.borrowCallbacks)
            return rgnUnsupported;
        try {
            const auto status = definition_.borrowCallbacks(definition_.user);
            // ABSENT classifies a native model, not a declined host-root loan.
            // Never let a host hook bypass the binding's required-root check.
            return status == rgnAbsent ? rgnCallbackFailure : status;
        } catch (...) {
            return rgnCallbackFailure;
        }
    }

    SourceRevision revision() const noexcept override {
        return rgn_java::revision(definition_.model);
    }

    std::optional<MovementCubicReference>
    cubicReference(const MovementCandidate& candidate) const noexcept override {
        if (!definition_.cubic || owner_ != std::this_thread::get_id())
            return std::nullopt;
        // O(1) time and stack for four controls and one wire candidate.
        // No allocation or retained candidate storage. Host work is separate
        // and must be pure and constant-time under the native capability contract.
        const auto input = movement_wire::candidate(candidate);
        const double nan = std::numeric_limits<double>::quiet_NaN();
        RgnHostMovementCubicReference result{
            {{nan, nan, nan}, {nan, nan, nan}, {nan, nan, nan}, {nan, nan, nan}}};
        try {
            if (definition_.cubic(definition_.user, &input, &result) != 1)
                return std::nullopt;
        } catch (...) {
            return std::nullopt;
        }
        const MovementCubicReference reference{{vector(result.controls[0]),
                                                vector(result.controls[1]),
                                                vector(result.controls[2]),
                                                vector(result.controls[3])}};
        const auto& request = candidate.request();
        if (!std::ranges::all_of(reference.controls, &Vec3::finite)
            || reference.controls.front() != Vec3{}
            || reference.controls.back() != request.terminal.position - request.initial.position)
            return std::nullopt;
        return reference;
    }

    bool permitsRetarget(const MovementCandidate& active,
                         double elapsed,
                         const MovementCandidate& replacement) const noexcept override {
        if (!definition_.retarget || owner_ != std::this_thread::get_id())
            return false;
        // Two fixed wire candidates, O(1) time and stack, no retained data.
        // The caller owns physical validation and the authority transaction.
        const auto current = movement_wire::candidate(active);
        const auto next = movement_wire::candidate(replacement);
        try {
            return definition_.retarget(definition_.user, &current, elapsed, &next) == 1;
        } catch (...) {
            return false;
        }
    }

    bool passiveTranslation() const noexcept override {
        return definition_.passiveTranslation != 0;
    }
    bool supportsAdvance(double begin, double end) const noexcept override {
        if (owner_ != std::this_thread::get_id())
            return false;
        try {
            return !definition_.advance || definition_.advance(definition_.user, begin, end) == 1;
        } catch (...) {
            return false;
        }
    }

    MovementPrediction
    predict(const MovementRequest& request, Vec3 gravity, WorkContext& context) const override {
        const RgnHostMovementRequest input{
            wire(request.initial), wire(request.terminal), request.body.value, request.duration};
        const auto force = wire(gravity);
        RgnHostMovementPrediction result{};
        result.contact = std::numeric_limits<uint32_t>::max();
        const auto status = invoke(context, [&](uint64_t token) {
            return definition_.predict(definition_.user, &input, &force, token, &result);
        });
        if (status != rgnReady) {
            const auto reason = status == rgnCollision ? MovementRefusal::collision
                                : status == rgnRefused || status == rgnUnsupported
                                    ? MovementRefusal::capability
                                    : MovementRefusal::none;
            return {movementCallbackStatus(status), reason, {}};
        }
        const auto contact = movementContact(result.contact);
        const auto initial = vector(result.initialVelocityChange);
        const auto terminal = vector(result.terminalVelocityChange);
        if (!contact || (passiveTranslation() && (initial != Vec3{} || terminal != Vec3{})))
            return {MovementStatus::callbackFailure, {}, {}};
        return {MovementStatus::ready,
                MovementRefusal::none,
                {initial, terminal, result.cost, result.priority, *contact, result.extension}};
    }

    MovementSampleResult sample(const MovementCandidate& candidate,
                                double elapsed,
                                WorkContext& context) const override {
        return evaluate(candidate, elapsed, context, nullptr);
    }
    MovementSampleResult sampleInWorld(const MovementCandidate& candidate,
                                       double elapsed,
                                       MovementWorld& world,
                                       WorkContext& context) const override {
        return evaluate(candidate, elapsed, context, &world);
    }
    MovementSampleResult evaluate(const MovementCandidate& candidate,
                                  double elapsed,
                                  WorkContext& context,
                                  MovementWorld* world) const {
        const auto input = movement_wire::candidate(candidate);
        RgnHostMovementSample result{};
        result.hasContact = std::numeric_limits<uint32_t>::max();
        const bool inWorld = world && definition_.evaluateInWorld;
        const auto callback = inWorld ? definition_.evaluateInWorld : definition_.evaluate;
        const auto status = invoke(
            context,
            [&](uint64_t token) {
                return callback(definition_.user, &input, elapsed, token, &result);
            },
            inWorld ? world : nullptr,
            &candidate);
        if (status != rgnReady)
            return {movementCallbackStatus(status), {}};
        if (result.reserved || result.hasContact > 1 || !valid(result.state)
            || (!result.hasContact && result.state.hasSupport))
            return {MovementStatus::callbackFailure, {}};
        const auto value = state(result.state);
        return {MovementStatus::ready,
                {value.position,
                 value.velocity,
                 vector(result.acceleration),
                 value.hostState,
                 result.hasContact ? std::optional{MovementSampleContact{value.support}}
                                   : std::nullopt}};
    }

    MovementBoundsResult bounds(const MovementCandidate& candidate,
                                double begin,
                                double end,
                                WorkContext& context) const override {
        const auto input = movement_wire::candidate(candidate);
        const double nan = std::numeric_limits<double>::quiet_NaN();
        RgnBounds result{{nan, nan, nan}, {nan, nan, nan}};
        const auto status = invoke(context, [&](uint64_t token) {
            return definition_.enclose(definition_.user, &input, begin, end, token, &result);
        });
        if (status != rgnReady)
            return {movementCallbackStatus(status), {}};
        auto box = Aabb::fromCorners(vector(result.minimum), vector(result.maximum));
        return box ? MovementBoundsResult{MovementStatus::ready, box}
                   : MovementBoundsResult{MovementStatus::callbackFailure, {}};
    }

private:
    RgnStatus invoke(WorkContext& context,
                     auto call,
                     MovementWorld* world = nullptr,
                     const MovementCandidate* candidate = nullptr) const noexcept {
        if (owner_ != std::this_thread::get_id())
            return rgnWrongThread;
        // O(1) fixed scope/stack per upcall, no retained map/owner or grant reset.
        // Scratch payload/upstream allocation and release of B blocks cost their
        // allocator's work and O(B) teardown; VM/host and model calculations excluded.
        if (!context.work.consume(1))
            return rgnWorkLimit;
        ModelScope scope(context, world, candidate);
        if (!scope.callback.token)
            return rgnNumericRange;
        try {
            return scope.outcome(call(scope.callback.token));
        } catch (const QuotaResource::LimitExceeded&) {
            return scope.outcome(rgnMemoryLimit);
        } catch (const std::bad_alloc&) {
            return scope.outcome(rgnAllocationFailure);
        } catch (...) {
            return scope.outcome(rgnCallbackFailure);
        }
    }

    const std::thread::id owner_ = std::this_thread::get_id();
    const RgnHostMovementDefinition definition_;
};
}

RgnStatus rgnMovementModelWorld(uint64_t token, RgnRevision* source, RgnVec3* gravity) {
    auto* scope = ModelScope::find(token);
    if (!scope)
        return rgnStale;
    if (!source || !gravity) {
        scope->latch(rgnInvalid);
        return rgnInvalid;
    }
    *source = {};
    *gravity = {};
    const auto status = worldQuery(*scope, [&](MovementWorld& world, const auto& candidate, auto&) {
        *source = {candidate.sourceRevision().identity, candidate.sourceRevision().revision};
        *gravity = wire(world.gravity());
        return vector(*gravity).finite() ? rgnReady : rgnInvalid;
    });
    if (status != rgnReady) {
        *source = {};
        *gravity = {};
    }
    return status;
}
RgnStatus
rgnMovementModelPose(uint64_t token, double elapsed, uint64_t* hostState, uint32_t* detail) {
    auto* scope = ModelScope::find(token);
    if (!scope)
        return rgnStale;
    if (!hostState || !detail) {
        scope->latch(rgnInvalid);
        return rgnInvalid;
    }
    *hostState = 0;
    *detail = rgnTrajectoryUnavailable;
    MovementStatus physical{MovementStatus::unsupported};
    const auto status = worldQuery(
        *scope, [&](MovementWorld& world, const auto& candidate, auto& context) -> RgnStatus {
            if (!std::isfinite(elapsed) || elapsed < 0 || elapsed > candidate.request().duration)
                return rgnInvalid;
            const auto value =
                world.samplePose(candidate.modelRevision(), candidate.request(), elapsed, context);
            physical = value.status;
            if (physical == MovementStatus::ready)
                *hostState = value.hostState;
            return wire(physical);
        });
    if (status != rgnReady)
        *hostState = 0;
    if (status != wire(physical))
        physical = movementCallbackStatus(status);
    *detail = movement_wire::detail(physical);
    return status;
}

RgnStatus rgn_java::borrowHostMovementCallbacks(const MovementModel& model) noexcept {
    // The C boundary creates only owned declarations/sampled models or this
    // host model. No dependency graph/map: O(1) lookup and one optional upcall.
    const auto* host = dynamic_cast<const HostMovement*>(&model);
    return host ? host->borrowCallbacks() : rgnAbsent;
}

RgnStatus rgnHostMovementModelCreate(const RgnHostMovementDefinition* definition,
                                     uint64_t maximumBytes,
                                     RgnMovementModel** model,
                                     uint64_t* retainedBytes) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!model || !retainedBytes)
        return rgnInvalid;
    *model = nullptr;
    *retainedBytes = 0;
    if (!definition || !definition->model.identity || !definition->model.revision
        || !definition->predict || !definition->evaluate || !definition->enclose
        || definition->passiveTranslation > 1 || definition->reserved)
        return rgnInvalid;
    *retainedBytes = sizeof(RgnMovementModel) + sizeof(HostMovement);
    if (*retainedBytes > maximumBytes)
        return rgnMemoryLimit;
    try {
        auto owner = std::make_unique<RgnMovementModel>();
        owner->model = std::make_shared<const HostMovement>(*definition);
        owner->ownsCallbacks = true;
        owner->report.model = definition->model;
        owner->report.handleBytes = sizeof(RgnMovementModel);
        owner->report.detail = rgnTrajectoryReady;
        *model = owner.release();
        return rgnReady;
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}
