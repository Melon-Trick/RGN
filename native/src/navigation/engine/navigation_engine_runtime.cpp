#include <beyond_the_stars/navigation/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/navigation/engine/navigation_engine_scheduler.h>
#include <beyond_the_stars/navigation/engine/navigation_engine_types.h>

#include <chrono>
#include <cmath>
#include <cstdint>
#include <memory>
#include <optional>
#include <utility>

namespace beyond_the_stars {

bool NavigationRegionPolicy::valid() const noexcept {
    return std::isfinite(minimumAgentRadius) && minimumAgentRadius >= 0.0F
           && maximumAgentRadius >= minimumAgentRadius && !std::isnan(maximumAgentRadius)
           && std::isfinite(traversalCostScale) && traversalCostScale > 0.0F;
}

NavigationEngineRequest::NavigationEngineRequest(
    std::shared_ptr<engine_detail::AsyncRequestState> state)
    : state_(std::move(state)) {}

std::uint64_t NavigationEngineRequest::id() const noexcept {
    return state_ ? state_->id() : 0;
}

bool NavigationEngineRequest::valid() const noexcept {
    return state_ != nullptr;
}

NavigationEngineRequestState NavigationEngineRequest::state() const noexcept {
    return state_ ? state_->state() : NavigationEngineRequestState::invalid;
}

bool NavigationEngineRequest::ready() const noexcept {
    const auto current = state();
    return current == NavigationEngineRequestState::succeeded
           || current == NavigationEngineRequestState::failed
           || current == NavigationEngineRequestState::cancelled;
}

bool NavigationEngineRequest::cancel() const noexcept {
    return state_ && state_->cancel();
}

bool NavigationEngineRequest::waitFor(std::chrono::milliseconds timeout) const {
    return state_ && state_->waitFor(timeout);
}

std::optional<NavigationStartResult> NavigationEngineRequest::result() const {
    return state_ ? state_->result() : std::nullopt;
}

bool NavigationTemporaryObstacleSettings::valid() const noexcept {
    return std::isfinite(stationarySpeedThreshold) && stationarySpeedThreshold >= 0.0F
           && std::isfinite(stationarySeconds) && stationarySeconds > 0.0F
           && std::isfinite(geometryPadding) && geometryPadding >= 0.0F;
}

bool NavigationTemporaryObstacleObservation::valid() const noexcept {
    return id != 0 && bounds.valid() && std::isfinite(speed) && speed >= 0.0F
           && std::isfinite(deltaSeconds) && deltaSeconds >= 0.0F;
}

} // namespace beyond_the_stars
