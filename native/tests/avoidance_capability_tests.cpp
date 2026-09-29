#include <beyond_the_stars/motion/agent/agent_profile.h>
#include <beyond_the_stars/motion/avoidance/avoidance_motion.h>
#include <beyond_the_stars/motion/avoidance/physical_avoidance.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/intent/steering_agents.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <cstdint>
#include <exception>
#include <iostream>
#include <optional>
#include <stdexcept>
using namespace beyond_the_stars;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
class HostSteering : public ISteeringAgents {
public:
    std::optional<Vec3> position(std::uint64_t) const override {
        return Vec3{};
    }
    std::optional<Vec3> velocity(std::uint64_t) const override {
        return Vec3{};
    }
    bool setPreferredVelocity(std::uint64_t, Vec3) override {
        return true;
    }
};
// An unknown host implementation proves consumers query a capability, not ORCA's concrete type.
// This fixture tests dispatch/ownership only; the physical suite certifies actual solver output.
class HostPhysical final : public HostSteering, public IPhysicalAvoidance {
public:
    bool observeMotion(std::uint64_t,
                       const NavigationAgentProfile&,
                       const MovementState& state,
                       const AvoidanceMotionSettings&) override {
        observed_ = state;
        return true;
    }
    bool observeMotion(std::uint64_t, const MovementState& state) override {
        observed_ = state;
        return true;
    }
    bool clearMotion(std::uint64_t) override {
        observed_.reset();
        return true;
    }
    std::optional<MovementState> motionState(std::uint64_t) const noexcept override {
        return observed_;
    }
    AvoidanceStepResult lastStep() const noexcept override {
        return {};
    }

private:
    std::optional<MovementState> observed_;
};
} // namespace
int main() {
    try {
        HostSteering steering;
        require(!queryPhysicalAvoidance(steering), "steering-only has no physical capability");
        require(!queryPhysicalAvoidance(static_cast<const ISteeringAgents&>(steering)),
                "const absence is explicit");
        HostPhysical host;
        ISteeringAgents& common = host;
        auto* physical = queryPhysicalAvoidance(common);
        require(physical, "unknown host physical implementation is substitutable");
        MovementState state;
        state.position = {1, 2, 3};
        state.velocity = {4, 5, 6};
        state.acceleration = {7, 8, 9};
        require(physical->observeMotion(1, NavigationAgentProfile{}, state),
                "profile observation through port");
        const auto* view = queryPhysicalAvoidance(static_cast<const ISteeringAgents&>(common));
        const auto actual = view->motionState(1);
        require(actual && actual->position == state.position && actual->velocity == state.velocity
                    && actual->acceleration == state.acceleration,
                "const port returns complete state unchanged");
        state.position = {3, 2, 1};
        require(physical->observeMotion(1, state)
                    && view->motionState(1)->position == state.position,
                "update through same borrowed port");
        require(physical->clearMotion(1) && !view->motionState(1), "clear through port");
        require(view->lastStep().status == AvoidanceStepStatus::success, "status through port");
        std::cout << "optional physical capability contracts passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
