#pragma once
#include <rgn/motion/models/navigation_motion_model.h>

#include <atomic>
#include <cstddef>
#include <string_view>

namespace rgn::test {
// Synchronous fixture decorator: the borrowed model outlives the probe. Counts
// invocations without changing model output; relaxed atomics also allow previews
// to call step concurrently. The final count is read after all calls have stopped.
class CountedMotionModel final : public INavigationMotionModel {
public:
    explicit CountedMotionModel(const INavigationMotionModel& model) : model_(model) {}
    std::string_view name() const noexcept override {
        return model_.name();
    }
    bool valid() const noexcept override {
        return model_.valid();
    }
    NavigationMotionStep step(const NavigationMotionState& state,
                              const NavigationMotionControl& control,
                              const NavigationMotionEnvironment& environment,
                              float deltaTime) const override {
        calls_.fetch_add(1, std::memory_order_relaxed);
        return model_.step(state, control, environment, deltaTime);
    }
    std::size_t calls() const noexcept {
        return calls_.load(std::memory_order_relaxed);
    }

private:
    const INavigationMotionModel& model_;
    mutable std::atomic<std::size_t> calls_;
};
} // namespace rgn::test
