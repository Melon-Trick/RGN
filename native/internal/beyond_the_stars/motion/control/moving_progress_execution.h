#pragma once
#include <beyond_the_stars/motion/agent/agent_profile.h>
#include <beyond_the_stars/motion/control/moving_formation_work.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <limits>
#include <optional>
#include <span>
namespace beyond_the_stars::moving_formation_detail {
inline NavigationAgentProfile progressDriver(Work& work) {
    NavigationAgentProfile driver{.domains = {navigation_domains::volume}, .actions = {}};
    driver.radius = 0;
    driver.maximumSpeed = driver.maximumAcceleration = driver.maximumDeceleration =
        driver.maximumJerk = std::numeric_limits<float>::max();
    for (const auto& agent : work.agents) {
        work.check();
        driver.maximumSpeed = std::min(driver.maximumSpeed, .9F * agent.profile.maximumSpeed);
        driver.maximumAcceleration =
            std::min(driver.maximumAcceleration, .9F * agent.profile.maximumAcceleration);
        driver.maximumDeceleration =
            std::min(driver.maximumDeceleration, .9F * agent.profile.maximumDeceleration);
        driver.maximumJerk = std::min(driver.maximumJerk, .9F * agent.profile.maximumJerk);
    }
    return driver;
}
// Synchronous borrowed timing policy. begin returns a positive scalar path length;
// position maps common phase to each member. refine changes only the next attempt's
// timing after a physical refusal. Geometry, endpoints, budgets and output certification
// belong to Work, not to the policy. No policy retains Work or returned forecast storage.
template <class Timing>
concept ProgressTiming =
    requires(Timing& timing, NavigationAgentProfile& driver, std::size_t member, float phase) {
        { timing.begin(driver) } -> std::same_as<float>;
        { timing.position(member, phase) } -> std::same_as<std::optional<Vec3>>;
        { timing.refine(driver) } -> std::same_as<void>;
    };
template <ProgressTiming Timing>
SharedBudgetVector<NavigationTimedPoint> executeRetimed(Work& work, Timing& timing) {
    const auto driverDomains = work.scratch(1, sizeof(NavDomain));
    auto driver = progressDriver(work);
    for (std::size_t attempt = 0; attempt < work.settings.maximumRetimingPasses; ++attempt) {
        work.check();
        auto forecast = work.storage<NavigationTimedPoint>();
        const auto prediction = work.progress(timing.begin(driver), driver, forecast);
        const float end = prediction.terminal.position.x;
        if (end <= 0 || forecast.size() < 2)
            work.fail(PathStatus::noPath, Reason::dynamics);
        if (work.append(forecast, end, [&](std::size_t member, float phase) {
                return timing.position(member, phase);
            })) {
            ++work.result.legs;
            return forecast;
        }
        timing.refine(driver);
    }
    work.fail(PathStatus::noPath, Reason::dynamics);
}
void executeAssembly(Work&, const NavigationTransform&, std::span<const Vec3>);
void restoreTerminal(Work&, const NavigationTransform&);
} // namespace beyond_the_stars::moving_formation_detail
