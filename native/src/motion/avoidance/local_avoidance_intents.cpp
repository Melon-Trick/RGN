
#include <beyond_the_stars/motion/avoidance/avoidance_motion.h>
#include <beyond_the_stars/motion/avoidance/intents/motion_intent_runtime.h>
#include <beyond_the_stars/motion/avoidance/local_avoidance.h>
#include <beyond_the_stars/motion/avoidance/local_avoidance_state.h>
#include <beyond_the_stars/motion/avoidance/physical_avoidance_intents.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>

namespace beyond_the_stars {
AvoidanceIntentResult
LocalAvoidanceSystem::stepWithIntents(std::span<const AvoidanceMotionIntent> sources,
                                      const AvoidanceIntentSettings& settings) {
    if (!implementation_) {
        AvoidanceIntentResult result;
        result.status = AvoidanceIntentStatus::invalidInput;
        return result;
    }
    class Runtime final : public avoidance_detail::IntentRuntime {
    public:
        explicit Runtime(Implementation& state) : state_(state) {}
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
            static_cast<void>(
                state_.certifyPrepared(state_.simulator.prepareVelocities(velocities)));
            return state_.last;
        }

    private:
        Implementation& state_;
    } runtime(*implementation_);
    return implementation_->intents.step(runtime, sources, settings);
}
} // namespace beyond_the_stars
