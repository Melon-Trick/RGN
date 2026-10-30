#pragma once
#include <rgn/planning/dynamic/navigation_dynamic_replanner.h>

#include <functional>
#include <utility>
namespace rgn {
/// Callback-local configuration of bounded route repair.
class ReplanSetup final {
public:
    ReplanSetup& maximumValidatedSegments(std::size_t value) {
        value_.maximumValidatedSegments = value;
        return *this;
    }
    ReplanSetup& maximumRepairCandidates(std::size_t value) {
        value_.maximumRepairCandidates = value;
        return *this;
    }
    ReplanSetup& enablePartialReplan(bool value) {
        value_.enablePartialReplan = value;
        return *this;
    }
    [[nodiscard]] NavigationReplanSettings settings() const {
        return value_;
    }

private:
    NavigationReplanSettings value_{};
};
template <class Configure>
[[nodiscard]] NavigationReplanSettings replanSettings(Configure&& configure) {
    ReplanSetup setup;
    std::invoke(std::forward<Configure>(configure), setup);
    return setup.settings();
}
} // namespace rgn
