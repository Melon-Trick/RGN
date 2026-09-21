#pragma once
#include <beyond_the_stars/engine/agents/navigation_navigator.h>

#include <utility>
namespace beyond_the_stars {
/// Shared callback-local autonomous request policy.
class NavigationMoveSetup final {
public:
    NavigationMoveSetup& query(QueryOptions value) {
        value_.query = std::move(value);
        return *this;
    }
    NavigationMoveSetup& usage(NavigationUsagePolicy value) {
        value_.usage = std::move(value);
        return *this;
    }
    NavigationMoveSetup& maximumInterVolumeGap(float value) {
        value_.maximumInterVolumeGap = std::move(value);
        return *this;
    }
    NavigationMoveSetup& arrivalDistance(float value) {
        value_.arrivalDistance = std::move(value);
        return *this;
    }
    NavigationMoveSetup& trackedTargetRepathDistance(float value) {
        value_.trackedTargetRepathDistance = std::move(value);
        return *this;
    }
    NavigationMoveSetup& replanCheckInterval(float value) {
        value_.replanCheckInterval = std::move(value);
        return *this;
    }
    NavigationMoveSetup& maximumReplans(std::size_t value) {
        value_.maximumReplans = std::move(value);
        return *this;
    }
    NavigationMoveSetup& queryPriority(int value) {
        value_.queryPriority = std::move(value);
        return *this;
    }
    NavigationMoveSetup& maximumQueryRuntime(std::chrono::milliseconds value) {
        value_.maximumQueryRuntime = std::move(value);
        return *this;
    }
    [[nodiscard]] NavigationMoveSettings settings() const {
        return value_;
    }

private:
    NavigationMoveSettings value_;
};
template <class Configure>
[[nodiscard]] NavigationMoveSettings navigationMoveSettings(Configure&& configure) {
    NavigationMoveSetup setup;
    std::forward<Configure>(configure)(setup);
    return setup.settings();
}
} // namespace beyond_the_stars
