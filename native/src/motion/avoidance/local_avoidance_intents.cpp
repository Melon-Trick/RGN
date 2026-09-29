
#include <beyond_the_stars/motion/avoidance/avoidance_motion.h>
#include <beyond_the_stars/motion/avoidance/intents/intent_preparation.h>
#include <beyond_the_stars/motion/avoidance/intents/motion_intent_runtime.h>
#include <beyond_the_stars/motion/avoidance/local_avoidance.h>
#include <beyond_the_stars/motion/avoidance/local_avoidance_state.h>
#include <beyond_the_stars/motion/avoidance/physical_avoidance_intents.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <new>
#include <span>
#include <utility>

#include "beyond_the_stars/motion/avoidance/prepared_avoidance_intents.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"

namespace beyond_the_stars {
class LocalAvoidanceSystem::LocalIntentRuntime final : public avoidance_detail::IntentRuntime {
public:
    explicit LocalIntentRuntime(Implementation& state) : state_(state) {}
    std::size_t size() const noexcept override {
        return state_.idByIndex.size();
    }
    float timeStep() const noexcept override {
        return state_.timeStep;
    }
    bool observe(std::uint64_t id, avoidance_detail::IntentObservation& out) const override {
        const auto index = state_.index(id);
        if (!index)
            return false;
        out.index = *index;
        out.radius = state_.simulator.getAgentRadius(*index);
        out.effectiveMaximumSpeed = state_.simulator.getAgentMaxSpeed(*index);
        out.preferred = convert(state_.simulator.getAgentPrefVelocity(*index));
        const auto found = state_.motion.find(id);
        if (found == state_.motion.end()) {
            out.state.position = convert(state_.simulator.getAgentPosition(*index));
            out.state.velocity = convert(state_.simulator.getAgentVelocity(*index));
            return true;
        }
        const auto& binding = found->second;
        out.state = binding.observed;
        out.profile = binding.profile;
        out.effectiveMaximumSpeed = std::min(out.effectiveMaximumSpeed, binding.profile[2]);
        out.centerOffset = binding.settings.centerOffset;
        out.clearanceRadius = binding.settings.clearanceRadius;
        out.support = binding.settings.terrain;
        out.stamp = binding.stamp;
        return true;
    }
    AvoidanceStepResult prepareReactive() override {
        static_cast<void>(state_.prepare());
        return state_.last;
    }
    Vec3 proposed(std::size_t index) const override {
        return convert(state_.simulator.proposedVelocity(index));
    }
    void commitReactive() noexcept override {
        state_.commit();
    }
    AvoidanceStepResult prepareForecast(std::span<const Vec3> velocities) override {
        if (velocities.size() != size())
            return {AvoidanceStepStatus::invalidInput, 0};
        static_cast<void>(state_.certifyPrepared(state_.simulator.prepareVelocities(velocities)));
        return state_.last;
    }

private:
    Implementation& state_;
};

AvoidanceIntentResult
LocalAvoidanceSystem::stepWithIntents(std::span<const AvoidanceMotionIntent> sources,
                                      const AvoidanceIntentSettings& settings) {
    if (!implementation_) {
        AvoidanceIntentResult result;
        result.status = AvoidanceIntentStatus::invalidInput;
        return result;
    }
    LocalIntentRuntime runtime(*implementation_);
    return implementation_->intents.step(runtime, sources, settings);
}
AvoidanceIntentCapture
LocalAvoidanceSystem::captureIntents(std::span<const AvoidanceMotionIntent> sources,
                                     const AvoidanceIntentSettings& settings,
                                     AvoidanceIntentCaptureStart start,
                                     AvoidanceIntentExecutionThread thread) {
    AvoidanceIntentCapture result;
    result.result.status = AvoidanceIntentStatus::invalidInput;
    if (!implementation_
        || (start != AvoidanceIntentCaptureStart::preparedCommand
            && start != AvoidanceIntentCaptureStart::controllerObservation)
        || (thread != AvoidanceIntentExecutionThread::owner
            && thread != AvoidanceIntentExecutionThread::worker))
        return result;
    LocalIntentRuntime runtime(*implementation_);
    auto captured = avoidance_detail::captureIntentPreparation(
        runtime,
        sources,
        settings,
        thread == AvoidanceIntentExecutionThread::worker,
        start == AvoidanceIntentCaptureStart::controllerObservation
            ? avoidance_detail::IntentCaptureStart::controllerObservation
            : avoidance_detail::IntentCaptureStart::preparedCommand);
    return wrapCapture(std::move(captured));
}
AvoidanceIntentCapture LocalAvoidanceSystem::wrapCapture(avoidance_detail::IntentCapture captured) {
    AvoidanceIntentCapture result;
    result.result = captured.result;
    try {
        if (captured.work)
            result.work = std::unique_ptr<PreparedAvoidanceIntents>(
                new PreparedAvoidanceIntents(std::move(captured.work)));
    } catch (const std::bad_alloc&) {
        result.result.status = AvoidanceIntentStatus::budgetExhausted;
        result.result.forecastStatus = PathStatus::budgetExceeded;
    }
    return result;
}
bool LocalAvoidanceSystem::retainPreparedIntents(PreparedAvoidanceIntents& work) {
    if (implementation_)
        implementation_->intents.invalidatePending();
    return implementation_ && work.work_ && implementation_->intents.retainPrepared(*work.work_);
}
AvoidanceIntentResult
LocalAvoidanceSystem::admitPreparedIntents(PreparedAvoidanceIntents& work,
                                           std::span<const AvoidanceMotionIntent> sources,
                                           const AvoidanceIntentSettings& settings,
                                           std::size_t elapsedSteps) {
    if (!implementation_ || !work.work_) {
        AvoidanceIntentResult result;
        result.status = AvoidanceIntentStatus::invalidInput;
        return result;
    }
    LocalIntentRuntime runtime(*implementation_);
    implementation_->intents.invalidatePending();
    return implementation_->intents.adoptPrepared(
        *work.work_, runtime, sources, settings, elapsedSteps);
}
AvoidanceIntentCapture
LocalAvoidanceSystem::beginIntentStep(std::span<const AvoidanceMotionIntent> sources,
                                      const AvoidanceIntentSettings& settings,
                                      AvoidanceIntentExecutionThread thread) {
    AvoidanceIntentCapture result;
    result.result.status = AvoidanceIntentStatus::invalidInput;
    if (!implementation_
        || (thread != AvoidanceIntentExecutionThread::owner
            && thread != AvoidanceIntentExecutionThread::worker))
        return result;
    LocalIntentRuntime runtime(*implementation_);
    auto captured = implementation_->intents.begin(
        runtime, sources, settings, thread == AvoidanceIntentExecutionThread::worker);
    return wrapCapture(std::move(captured));
}
AvoidanceIntentResult
LocalAvoidanceSystem::finishIntentStep(PreparedAvoidanceIntents& work,
                                       std::span<const AvoidanceMotionIntent> sources,
                                       const AvoidanceIntentSettings& settings) {
    if (!implementation_ || !work.work_) {
        AvoidanceIntentResult result;
        result.status = AvoidanceIntentStatus::invalidInput;
        return result;
    }
    LocalIntentRuntime runtime(*implementation_);
    return implementation_->intents.finish(*work.work_, runtime, sources, settings);
}
} // namespace beyond_the_stars
