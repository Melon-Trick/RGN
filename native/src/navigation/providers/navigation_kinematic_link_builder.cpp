#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/providers/navigation_kinematic_link_builder.h>
#include <beyond_the_stars/navigation/raycasting/navigation_raycaster.h>
#include <beyond_the_stars/navigation/volume/volume.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>
#include <beyond_the_stars/planning/core/navigation_domain_transition.h>

#include <cmath>
#include <cstddef>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace beyond_the_stars {
namespace {
float boundsGap(const Aabb& a, const Aabb& b) {
    const Vec3 first = a.closestPoint(b.center());
    const Vec3 second = b.closestPoint(first);
    return distance(first, second);
}
bool collisionFree(const Volume& first,
                   const Volume& second,
                   Vec3 start,
                   Vec3 velocity,
                   Vec3 gravity,
                   float duration,
                   std::size_t samples,
                   float radius) {
    Vec3 previous = start;
    for (std::size_t index = 1; index <= samples; ++index) {
        const float time = duration * static_cast<float>(index) / static_cast<float>(samples);
        const Vec3 point = start + velocity * time + gravity * (0.5F * time * time);
        if (first.contains(previous) && first.contains(point)
            && !NavigationRaycaster::lineOfSight(first, previous, point, radius))
            return false;
        if (second.contains(previous) && second.contains(point)
            && !NavigationRaycaster::lineOfSight(second, previous, point, radius))
            return false;
        previous = point;
    }
    return true;
}
} // namespace

bool NavigationKinematicLinkSettings::valid() const noexcept {
    return std::isfinite(maximumGap) && maximumGap >= 0.0F && std::isfinite(maximumHeightDifference)
           && maximumHeightDifference >= 0.0F && std::isfinite(endpointInset)
           && endpointInset >= 0.0F && std::isfinite(minimumLaunchSpeed)
           && minimumLaunchSpeed >= 0.0F && std::isfinite(maximumLaunchSpeed)
           && maximumLaunchSpeed >= minimumLaunchSpeed && std::isfinite(minimumFlightTime)
           && minimumFlightTime > 0.0F && std::isfinite(maximumFlightTime)
           && maximumFlightTime >= minimumFlightTime && flightTimeSamples > 0 && arcSamples > 1
           && maximumProviderPairs > 0 && maximumLinks > 0 && std::isfinite(agentRadius)
           && agentRadius >= 0.0F && gravity.finite() && jumpAction.valid();
}

NavigationKinematicLinkCandidates NavigationKinematicLinkBuilder::generateBallistic(
    std::span<const NavigationKinematicLinkSource> sources,
    const NavigationKinematicLinkSettings& settings) {
    NavigationKinematicLinkCandidates result;
    auto& report = result.diagnostics;
    if (!settings.valid())
        return result;
    for (std::size_t i = 0; i < sources.size(); ++i)
        for (std::size_t j = i + 1; j < sources.size(); ++j) {
            if (report.consideredPairs >= settings.maximumProviderPairs
                || result.links.size() >= settings.maximumLinks) {
                report.budgetExhausted = true;
                return result;
            }
            ++report.consideredPairs;
            const auto& first = sources[i].volume;
            const auto& second = sources[j].volume;
            if (!first || !second || sources[i].provider == 0 || sources[j].provider == 0
                || sources[i].provider == sources[j].provider
                || boundsGap(first->volumeBounds(), second->volumeBounds()) > settings.maximumGap) {
                ++report.rejectedGeometry;
                continue;
            }
            Vec3 entry = first->volumeBounds().closestPoint(second->volumeBounds().center());
            Vec3 exit = second->volumeBounds().closestPoint(entry);
            entry += (first->volumeBounds().center() - entry).normalized() * settings.endpointInset;
            exit += (second->volumeBounds().center() - exit).normalized() * settings.endpointInset;
            if (std::abs(exit.z - entry.z) > settings.maximumHeightDifference) {
                ++report.rejectedGeometry;
                continue;
            }
            Vec3 selectedVelocity{};
            float selectedDuration{};
            bool kinematic = false;
            bool clear = false;
            for (std::size_t sample = 0; sample <= settings.flightTimeSamples; ++sample) {
                const float blend =
                    static_cast<float>(sample) / static_cast<float>(settings.flightTimeSamples);
                const float duration =
                    std::lerp(settings.minimumFlightTime, settings.maximumFlightTime, blend);
                const Vec3 velocity =
                    (exit - entry - settings.gravity * (0.5F * duration * duration)) / duration;
                const float speed = velocity.length();
                if (speed < settings.minimumLaunchSpeed || speed > settings.maximumLaunchSpeed)
                    continue;
                kinematic = true;
                if (!collisionFree(*first,
                                   *second,
                                   entry,
                                   velocity,
                                   settings.gravity,
                                   duration,
                                   settings.arcSamples,
                                   settings.agentRadius))
                    continue;
                selectedVelocity = velocity;
                selectedDuration = duration;
                clear = true;
                break;
            }
            if (!kinematic) {
                ++report.rejectedKinematics;
                continue;
            }
            if (!clear) {
                ++report.rejectedCollision;
                continue;
            }
            NavDomainTransition transition;
            transition.fromProvider = sources[i].provider;
            transition.toProvider = sources[j].provider;
            transition.entry = entry;
            transition.exit = exit;
            transition.action = settings.jumpAction;
            transition.bidirectional = settings.bidirectional;
            transition.traversalCost = selectedDuration;
            transition.constraint.motion = NavigationTransitionMotion::ballistic;
            transition.constraint.entryDirection = selectedVelocity.normalized();
            transition.constraint.exitDirection =
                (selectedVelocity + settings.gravity * selectedDuration).normalized();
            transition.constraint.minimumSpeed = settings.minimumLaunchSpeed;
            transition.constraint.maximumSpeed = settings.maximumLaunchSpeed;
            transition.constraint.duration = selectedDuration;
            transition.constraint.gravity = settings.gravity;
            result.links.push_back(std::move(transition));
        }
    return result;
}

std::optional<NavDomainTransition>
NavigationKinematicLinkBuilder::buildGuided(NavProviderId from,
                                            NavProviderId to,
                                            std::vector<Vec3> guidePoints,
                                            float maximumSpeed,
                                            NavAction action,
                                            bool bidirectional,
                                            float traversalCost) {
    if (guidePoints.size() < 2)
        return std::nullopt;
    NavDomainTransition transition;
    transition.fromProvider = from;
    transition.toProvider = to;
    transition.entry = guidePoints.front();
    transition.exit = guidePoints.back();
    transition.action = action;
    transition.bidirectional = bidirectional;
    transition.traversalCost = traversalCost;
    transition.constraint.motion = NavigationTransitionMotion::guided;
    transition.constraint.maximumSpeed = maximumSpeed;
    transition.constraint.guidePoints = std::move(guidePoints);
    transition.constraint.entryDirection =
        (transition.constraint.guidePoints[1] - transition.constraint.guidePoints[0]).normalized();
    transition.constraint.exitDirection =
        (transition.constraint.guidePoints.back()
         - transition.constraint.guidePoints[transition.constraint.guidePoints.size() - 2])
            .normalized();
    return transition.valid() ? std::make_optional(std::move(transition)) : std::nullopt;
}
} // namespace beyond_the_stars
