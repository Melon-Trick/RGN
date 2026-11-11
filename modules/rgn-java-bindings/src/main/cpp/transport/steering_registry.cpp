// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "steering_registry.h"
#include "steering_program.h"
#include "borrow_token.h"
#include "plan.h"
#include <array>
#include <bit>
#include <limits>
#include <thread>
#include <type_traits>

namespace {
using namespace rgn;
using namespace rgn_java;
using namespace rgn_java::steering_wire;

struct RegistryState {
    explicit RegistryState(const RgnSteeringRegistryInput& input)
        : maximumStrategies(input.maximumStrategies), maximumKeyBytes(input.maximumKeyBytes),
          work(input.work) {
        (void)work.consume(1);
    }
    std::uint64_t maximumStrategies, maximumKeyBytes;
    std::uint64_t strategies{}, keyBytes{};
    WorkBudget work;
    SteeringRegistry registry;
};

struct CallbackScope {
    explicit CallbackScope(WorkContext& value);
    CallbackScope(const CallbackScope&) = delete;
    CallbackScope& operator=(const CallbackScope&) = delete;
    ~CallbackScope();
    WorkContext& work;
    const std::uint64_t token{borrowToken()};
    CallbackScope* previous{};
    SteeringStatus failure{SteeringStatus::ready};
};
thread_local CallbackScope* activeCallback{};
CallbackScope::CallbackScope(WorkContext& value) : work(value), previous(activeCallback) {
    activeCallback = this;
}
CallbackScope::~CallbackScope() {
    activeCallback = previous;
}

void facingObservation(const SteeringFacingObservation& source,
                       RgnSteeringFacingObservation& output,
                       RgnVec3& up) noexcept {
    output = {wire(source.forward), wire(source.angularVelocity), wireEpoch(source.epoch), nullptr};
    if (source.upHint) {
        up = wire(*source.upHint);
        output.upHint = &up;
    }
}

RgnSteeringAlgorithmDrive driveTarget(const SteeringDriveTarget& source) noexcept {
    RgnSteeringAlgorithmDrive result{};
    std::visit(
        [&](const auto& target) {
            using Target = std::decay_t<decltype(target)>;
            if constexpr (std::is_same_v<Target, SteeringDirectionTarget>) {
                result.kind = rgnSteeringDriveDirection;
                result.value.direction = {wire(target.direction), target.speed};
            } else if constexpr (std::is_same_v<Target, SteeringVelocityTarget>) {
                result.kind = rgnSteeringDriveVelocity;
                result.value.velocity = wire(target.velocity);
            } else if constexpr (std::is_same_v<Target, SteeringDirectedAccelerationTarget>) {
                result.kind = rgnSteeringDriveDirectedAcceleration;
                result.value.directedAcceleration = {wire(target.direction), target.magnitude};
            } else if constexpr (std::is_same_v<Target, SteeringAccelerationTarget>) {
                result.kind = rgnSteeringDriveAcceleration;
                result.value.acceleration = wire(target.acceleration);
            } else if constexpr (std::is_same_v<Target, SteeringBrakeTarget>) {
                result.kind = rgnSteeringDriveBrake;
                result.value.deceleration = target.deceleration;
            } else {
                result.kind = rgnSteeringDriveCoast;
            }
        },
        source);
    return result;
}

// Fixed record/variant copies use O(1) time and stack memory, independently
// of registry size and agent count. No keys, allocations or host effects.
// All pointers borrow this adapter or the native input through the callback.
class AlgorithmWire {
public:
    AlgorithmWire(const AlgorithmWire&) = delete;
    AlgorithmWire& operator=(const AlgorithmWire&) = delete;
    AlgorithmWire(const SteeringInput& source, const SteeringSettings& limits)
        : input{.observed = wire(source.observed),
                .target = {wire(source.target), nullptr},
                .interval = source.interval},
          settings{limits.maximumSpeed,
                   limits.maximumAcceleration,
                   limits.arrivalRadius,
                   limits.slowingRadius,
                   limits.maximumTerms,
                   limits.maximumScratchBytes} {
        if (source.motion) {
            const auto& value = *source.motion;
            motion_ = {wire(value.velocity),
                       wireRevision(value.frame),
                       wireRevision(value.observation),
                       value.sampledAt,
                       value.validUntil,
                       value.timeModel == SteeringTargetTimeModel::linear
                           ? rgnSteeringLinearTarget
                           : rgnSteeringInstantaneousTarget,
                       0};
            input.target.motion = &motion_;
        }
        if (source.epoch) {
            epoch_ = wireEpoch(*source.epoch);
            input.epoch = &epoch_;
        }
        if (source.planeNormal) {
            planeNormal_ = wire(*source.planeNormal);
            input.planeNormal = &planeNormal_;
        }
        if (source.reversalAxis) {
            reversalAxis_ = wire(*source.reversalAxis);
            input.reversalAxis = &reversalAxis_;
        }
        if (source.facing) {
            facingObservation(*source.facing, facing_, up_);
            input.facing = &facing_;
        }
        if (source.displacementPrediction) {
            const auto& value = *source.displacementPrediction;
            displacement_ = {wire(value.displacement), value.horizon, wireEpoch(value.epoch)};
            input.displacementPrediction = &displacement_;
        }
        if (source.attitudeTarget) {
            facingObservation(*source.attitudeTarget, attitude_, attitudeUp_);
            input.attitudeTarget = &attitude_;
        }
        if (source.plane) {
            const auto& value = *source.plane;
            plane_ = {wire(value.origin),
                      wire(value.normal),
                      value.signedDistance,
                      wireEpoch(value.epoch)};
            input.plane = &plane_;
        }
        if (source.drive) {
            drive_ = driveTarget(*source.drive);
            input.drive = &drive_;
        }
        if (source.angularVelocityTarget) {
            const auto& value = *source.angularVelocityTarget;
            angular_ = {wire(value.velocity), wireEpoch(value.epoch)};
            input.angularVelocityTarget = &angular_;
        }
        if (source.linearPlaneNormal) {
            linearPlaneNormal_ = wire(*source.linearPlaneNormal);
            input.linearPlaneNormal = &linearPlaneNormal_;
        }
        if (source.radiusProgram) {
            const auto& value = *source.radiusProgram;
            radius_ = {
                wireEpoch(value.begin), value.endTime, value.initialRadius, value.finalRadius};
            input.radiusProgram = &radius_;
        }
        if (source.ellipse) {
            const auto& value = *source.ellipse;
            ellipse_ = {wire(value.firstAxis), value.firstRadius, value.secondRadius};
            input.ellipse = &ellipse_;
        }
        if (source.orbitFrame) {
            const auto& value = *source.orbitFrame;
            frame_ = {wire(value.origin),
                      wire(value.forward),
                      wire(value.upHint),
                      wire(value.linearVelocity),
                      wire(value.angularVelocity),
                      wireEpoch(value.epoch),
                      wireRevision(value.revision)};
            input.orbitFrame = &frame_;
        }
        if (source.lead) {
            const auto& value = *source.lead;
            lead_ = {wire(value.acceleration), value.anticipation, value.modelUntil};
            input.lead = &lead_;
        }
        settings.fleeDistance = limits.flee ? &limits.flee->safeDistance : nullptr;
        if (limits.prediction) {
            const auto& value = *limits.prediction;
            prediction_ = {value.maximumPredictionTime,
                           value.maximumTargetAcceleration ? &*value.maximumTargetAcceleration
                                                           : nullptr};
            settings.prediction = &prediction_;
        }
        if (limits.range) {
            const auto& value = *limits.range;
            range_ = {value.minimumDistance,
                      value.preferredDistance,
                      value.maximumDistance,
                      value.responseTime};
            settings.range = &range_;
        }
        settings.tangentialSpeed = limits.tangential ? &limits.tangential->speed : nullptr;
        if (limits.facing) {
            const auto& value = *limits.facing;
            facingSettings_ = {
                value.responseTime, value.maximumAngularSpeed, value.maximumAngularAcceleration};
            settings.facing = &facingSettings_;
        }
        settings.planeResponseTime = limits.plane ? &limits.plane->responseTime : nullptr;
        settings.rendezvousResponseTime =
            limits.rendezvousResponseTime ? &*limits.rendezvousResponseTime : nullptr;
        if (limits.spring) {
            const auto& value = *limits.spring;
            spring_ = {value.stiffness,
                       value.damping,
                       value.maximumInterval,
                       value.preferredDistance ? &*value.preferredDistance : nullptr};
            settings.spring = &spring_;
        }
    }
    RgnSteeringAlgorithmInput input;
    RgnSteeringAlgorithmSettings settings;

private:
    RgnSteeringEpoch epoch_{};
    RgnSteeringTargetMotion motion_{};
    RgnVec3 planeNormal_{}, reversalAxis_{}, linearPlaneNormal_{}, up_{}, attitudeUp_{};
    RgnSteeringFacingObservation facing_{}, attitude_{};
    RgnSteeringDisplacement displacement_{};
    RgnSteeringAlgorithmPlane plane_{};
    RgnSteeringAlgorithmDrive drive_{};
    RgnSteeringAngularVelocity angular_{};
    RgnSteeringRadiusProgram radius_{};
    RgnSteeringEllipse ellipse_{};
    RgnSteeringFrame frame_{};
    RgnSteeringLead lead_{};
    RgnSteeringPredictionSettings prediction_{};
    RgnSteeringRangeSettings range_{};
    RgnSteeringFacingSettings facingSettings_{};
    RgnSteeringSpringSettings spring_{};
};

SteeringVelocity invoke(const RgnSteeringAlgorithmDefinition& definition,
                        bool validation,
                        const SteeringInput& input,
                        const SteeringSettings& settings,
                        WorkContext& work) {
    const AlgorithmWire wireInput(input, settings);
    CallbackScope scope(work);
    if (!scope.token)
        return {SteeringStatus::numericRange, {}};
    RgnSteeringAlgorithmResult result{};
    const auto callback = validation ? definition.validate : definition.calculate;
    const auto code =
        callback(definition.user, &wireInput.input, &wireInput.settings, scope.token, &result);
    if (scope.failure != SteeringStatus::ready)
        return {scope.failure, {}};
    if (result.reserved || result.hasVelocity > 1 || result.passiveTranslation > 1
        || (validation && (result.hasVelocity || result.passiveTranslation)))
        return {SteeringStatus::invalidInput, {}};
    return {observationStatus(code, result.issue),
            result.hasVelocity ? std::optional{vector(result.velocity)} : std::nullopt,
            result.passiveTranslation != 0};
}

constexpr std::array axes{SteeringAxis::linear,
                          SteeringAxis::radial,
                          SteeringAxis::tangential,
                          SteeringAxis::angular,
                          SteeringAxis::normal,
                          SteeringAxis::drive};
}

struct RgnSteeringRegistry {
    const std::thread::id owner{std::this_thread::get_id()};
    std::shared_ptr<RegistryState> state;
    explicit RgnSteeringRegistry(const RgnSteeringRegistryInput& input)
        : state(std::make_shared<RegistryState>(input)) {}
};

namespace {
RgnStatus check(const RgnSteeringRegistry* handle) noexcept {
    if (rgn_java::CallGuard::busy())
        return rgnReentrant;
    if (!handle)
        return rgnInvalid;
    return handle->owner == std::this_thread::get_id() ? rgnReady : rgnWrongThread;
}
void report(const RgnSteeringRegistry* handle, RgnSteeringRegistryReport& output) noexcept {
    output = {handle->state->strategies,
              handle->state->keyBytes,
              handle->state->work.used(),
              sizeof(RgnSteeringRegistry)};
}
}

RgnStatus rgn_java::steering_wire::borrowRegistry(const RgnSteeringRegistry* handle,
                                                  const rgn::SteeringRegistry*& output) noexcept {
    output = nullptr;
    if (const auto status = check(handle); status != rgnReady)
        return status;
    output = &handle->state->registry;
    return rgnReady;
}
RgnStatus rgn_java::steering_wire::shareRegistry(
    const RgnSteeringRegistry* handle,
    std::shared_ptr<const rgn::SteeringRegistry>& output) noexcept {
    if (const auto status = check(handle); status != rgnReady)
        return status;
    output = {handle->state, &handle->state->registry};
    return rgnReady;
}

extern "C" RgnStatus rgnSteeringRegistryCreate(const RgnSteeringRegistryInput* input,
                                               RgnSteeringRegistry** output,
                                               RgnSteeringRegistryReport* details) {
    if (!output || !details)
        return rgnInvalid;
    *output = nullptr;
    *details = {};
    if (CallGuard::busy())
        return rgnReentrant;
    if (!input || input->maximumKeyBytes > PTRDIFF_MAX)
        return rgnInvalid;
    if (!input->work)
        return rgnWorkLimit;
    const CallGuard call;
    try {
        auto result = std::make_unique<RgnSteeringRegistry>(*input);
        report(result.get(), *details);
        *output = result.release();
        return rgnReady;
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}
extern "C" RgnStatus rgnSteeringRegistryAdd(RgnSteeringRegistry* handle,
                                            RgnSteeringKey key,
                                            const RgnSteeringAlgorithmDefinition* definition,
                                            RgnSteeringRegistryReport* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    if (const auto status = check(handle); status != rgnReady)
        return status;
    const CallGuard call;
    struct ReportOnExit {
        RgnSteeringRegistry* handle;
        RgnSteeringRegistryReport& output;
        ~ReportOnExit() {
            report(handle, output);
        }
    } onExit{handle, *output};
    auto& state = *handle->state;
    if (!definition || !definition->calculate || definition->reserved
        || definition->axis >= axes.size() || !key.data || !key.bytes || key.bytes > PTRDIFF_MAX)
        return rgnInvalid;
    if (state.strategies >= state.maximumStrategies
        || key.bytes > state.maximumKeyBytes - state.keyBytes)
        return rgnMemoryLimit;
    if (!state.work.consume(1) || !state.work.consume(key.bytes))
        return rgnWorkLimit;
    try {
        const auto owned = *definition;
        SteeringFunction calculate = [owned](const auto& input, const auto& limits, auto& work) {
            return invoke(owned, false, input, limits, work);
        };
        SteeringValidation validate;
        if (owned.validate)
            validate = [owned](const auto& input, const auto& limits, auto& work) {
                return invoke(owned, true, input, limits, work).status;
            };
        // N custom entries and B key bytes retain O(N+B) standard-owned storage.
        // Per add, copy/charge K key bytes and one role, plus O(log(R+N))
        // map comparisons, each up to O(K), for R integrated modes. Allocation
        // costs and captured host data are external to this credit accounting.
        if (!state.registry.add(std::string(key.data, key.bytes),
                                std::move(calculate),
                                std::move(validate),
                                axes[owned.axis]))
            return rgnInvalid;
        ++state.strategies;
        state.keyBytes += key.bytes;
        return rgnReady;
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}
extern "C" RgnStatus rgnSteeringRegistryInspect(const RgnSteeringRegistry* handle,
                                                RgnSteeringRegistryReport* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    if (const auto status = check(handle); status != rgnReady)
        return status;
    report(handle, *output);
    return rgnReady;
}
extern "C" RgnStatus rgnSteeringRegistryDestroy(RgnSteeringRegistry* handle) {
    if (const auto status = check(handle); status != rgnReady)
        return status;
    if (handle->state.use_count() != 1)
        return rgnAuthorityUnresolved;
    const CallGuard call;
    delete handle;
    return rgnReady;
}
extern "C" RgnStatus rgnSteeringAlgorithmRemaining(uint64_t token, uint64_t* output) {
    if (!output)
        return rgnInvalid;
    *output = 0;
    if (!activeCallback || activeCallback->token != token)
        return rgnStale;
    *output = activeCallback->work.work.limit() - activeCallback->work.work.used();
    return rgnReady;
}
extern "C" RgnStatus rgnSteeringAlgorithmConsume(uint64_t token, uint64_t credits) {
    if (!activeCallback || activeCallback->token != token)
        return rgnStale;
    return activeCallback->work.work.consume(credits) ? rgnReady : rgnWorkLimit;
}
extern "C" RgnStatus
rgnSteeringAlgorithmAllocate(uint64_t token, uint64_t bytes, uint64_t alignment, void** output) {
    if (output)
        *output = nullptr;
    if (!activeCallback || activeCallback->token != token)
        return rgnStale;
    auto& scope = *activeCallback;
    if (!output) {
        scope.failure = SteeringStatus::invalidInput;
        return rgnInvalid;
    }
    if (!bytes || bytes > PTRDIFF_MAX || !std::has_single_bit(alignment)
        || alignment > PTRDIFF_MAX) {
        scope.failure = SteeringStatus::invalidInput;
        return rgnInvalid;
    }
    if (!scope.work.work.consume(1))
        return rgnWorkLimit;
    try {
        *output = scope.work.memory.allocate(bytes, alignment);
        return rgnReady;
    } catch (const std::bad_alloc&) {
        scope.failure = SteeringStatus::allocationFailure;
        return rgnAllocationFailure;
    } catch (...) {
        scope.failure = SteeringStatus::callbackFailure;
        return rgnCallbackFailure;
    }
}
