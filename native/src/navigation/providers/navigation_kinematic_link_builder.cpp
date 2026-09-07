#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/providers/navigation_kinematic_link_builder.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>
#include <beyond_the_stars/planning/core/navigation_domain_transition.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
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
bool collisionFree(const TrajectoryConstraint& collision,
                   Vec3 start,
                   Vec3 end,
                   Vec3 velocity,
                   Vec3 gravity,
                   float duration,
                   std::size_t samples,
                   float radius) {
    Vec3 previous = start;
    double previousTime = 0;
    double previousError = 0;
    const double acceleration = std::hypot(static_cast<double>(gravity.x),
                                           static_cast<double>(gravity.y),
                                           static_cast<double>(gravity.z));
    for (std::size_t index = 0; index < samples; ++index) {
        const double time = index + 1 == samples
                                ? static_cast<double>(duration)
                                : static_cast<double>(duration) * static_cast<double>(index + 1)
                                      / static_cast<double>(samples);
        if (!(time > previousTime))
            return false;
        const double halfTimeSquared = 0.5 * time * time;
        const std::array position{
            static_cast<double>(start.x) + static_cast<double>(velocity.x) * time
                + static_cast<double>(gravity.x) * halfTimeSquared,
            static_cast<double>(start.y) + static_cast<double>(velocity.y) * time
                + static_cast<double>(gravity.y) * halfTimeSquared,
            static_cast<double>(start.z) + static_cast<double>(velocity.z) * time
                + static_cast<double>(gravity.z) * halfTimeSquared};
        if (!std::ranges::all_of(position, [](double value) {
                return std::isfinite(value)
                       && std::abs(value) <= static_cast<double>(std::numeric_limits<float>::max());
            }))
            return false;
        const Vec3 point = index + 1 == samples ? end
                                                : Vec3{static_cast<float>(position[0]),
                                                       static_cast<float>(position[1]),
                                                       static_cast<float>(position[2])};
        if (!point.finite())
            return false;
        // For constant acceleration, max ||parabola - chord|| = ||g|| * dt^2 / 8.
        // Include endpoint conversion/pinning error and a conservative double-evaluation guard.
        // This is O(samples) swept queries, O(1) storage; no endpoint-only collision sampling.
        const double magnitude =
            std::abs(static_cast<double>(start.x)) + std::abs(static_cast<double>(start.y))
            + std::abs(static_cast<double>(start.z))
            + (std::abs(static_cast<double>(velocity.x)) + std::abs(static_cast<double>(velocity.y))
               + std::abs(static_cast<double>(velocity.z)))
                  * time
            + (std::abs(static_cast<double>(gravity.x)) + std::abs(static_cast<double>(gravity.y))
               + std::abs(static_cast<double>(gravity.z)))
                  * halfTimeSquared;
        const double error = std::hypot(static_cast<double>(point.x) - position[0],
                                        static_cast<double>(point.y) - position[1],
                                        static_cast<double>(point.z) - position[2])
                             + 32 * std::numeric_limits<double>::epsilon() * magnitude;
        const double interval = time - previousTime;
        const double required = static_cast<double>(radius) + acceleration * interval * interval / 8
                                + std::max(previousError, error);
        if (!std::isfinite(required)
            || required >= static_cast<double>(std::numeric_limits<float>::max()))
            return false;
        const float sweptRadius =
            std::nextafter(static_cast<float>(required), std::numeric_limits<float>::infinity());
        if (!std::isfinite(sweptRadius) || !collision.permitsSegment(previous, point, sweptRadius))
            return false;
        previous = point;
        previousTime = time;
        previousError = error;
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
           && maximumFlightTime >= minimumFlightTime && flightTimeSamples > 0
           && flightTimeSamples < std::numeric_limits<std::size_t>::max() && arcSamples > 1
           && maximumProviderPairs > 0 && maximumLinks > 0 && std::isfinite(agentRadius)
           && agentRadius >= 0.0F && gravity.finite() && jumpAction.valid();
}

NavigationKinematicLinkCandidates NavigationKinematicLinkBuilder::generateBallistic(
    std::span<const NavigationKinematicLinkSource> sources,
    const TrajectoryConstraint& collision,
    const NavigationKinematicLinkSettings& settings) {
    NavigationKinematicLinkCandidates result;
    auto& report = result.diagnostics;
    if (!settings.valid())
        return result;
    const auto collisionStamp = collision.stamp();
    const auto finish = [&]() {
        if (collision.stamp() != collisionStamp) {
            report.staleCollision = true;
            result.links.clear();
        }
        return std::move(result);
    };
    for (std::size_t i = 0; i < sources.size(); ++i)
        for (std::size_t j = i + 1; j < sources.size(); ++j) {
            if (report.consideredPairs >= settings.maximumProviderPairs
                || result.links.size() >= settings.maximumLinks) {
                report.budgetExhausted = true;
                return finish();
            }
            ++report.consideredPairs;
            const Volume* first = sources[i].volume.get();
            const Volume* second = sources[j].volume.get();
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
            if (!VolumeTrajectoryConstraint(*first).permitsSegment(
                    entry, entry, settings.agentRadius)
                || !VolumeTrajectoryConstraint(*second).permitsSegment(
                    exit, exit, settings.agentRadius)) {
                ++report.rejectedCollision;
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
                const float reverseSpeed = (velocity + settings.gravity * duration).length();
                if (!velocity.finite() || !std::isfinite(speed) || velocity.normalized() == Vec3{}
                    || speed < settings.minimumLaunchSpeed || speed > settings.maximumLaunchSpeed
                    || (settings.bidirectional
                        && (!std::isfinite(reverseSpeed)
                            || (velocity + settings.gravity * duration).normalized() == Vec3{}
                            || reverseSpeed < settings.minimumLaunchSpeed
                            || reverseSpeed > settings.maximumLaunchSpeed)))
                    continue;
                kinematic = true;
                if (!collisionFree(collision,
                                   entry,
                                   exit,
                                   velocity,
                                   settings.gravity,
                                   duration,
                                   settings.arcSamples,
                                   settings.agentRadius))
                    continue;
                if (settings.bidirectional
                    && !collisionFree(
                        collision,
                        exit,
                        entry,
                        (entry - exit - settings.gravity * (0.5F * duration * duration)) / duration,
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
    return finish();
}

std::optional<NavDomainTransition>
NavigationKinematicLinkBuilder::buildGuided(NavProviderId from,
                                            NavProviderId to,
                                            const TrajectoryConstraint& collision,
                                            std::vector<Vec3> guidePoints,
                                            float maximumSpeed,
                                            float agentRadius,
                                            NavAction action,
                                            bool bidirectional,
                                            float traversalCost) {
    if (guidePoints.size() < 2 || !std::isfinite(agentRadius) || agentRadius < 0.0F)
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
    return validateGuided(transition, collision, agentRadius)
               ? std::make_optional(std::move(transition))
               : std::nullopt;
}

bool NavigationKinematicLinkBuilder::validateGuided(const NavDomainTransition& transition,
                                                    const TrajectoryConstraint& collision,
                                                    float agentRadius) {
    const auto& rail = transition.constraint.guidePoints;
    if (!transition.valid() || transition.constraint.motion != NavigationTransitionMotion::guided
        || rail.size() < 2 || !std::isfinite(agentRadius) || agentRadius < 0.0F
        || transition.entry != rail.front() || transition.exit != rail.back())
        return false;
    const auto stamp = collision.stamp();
    for (const Vec3 point : rail)
        if (!collision.contains(point))
            return false;
    // The authored trajectory is a polyline: the swept sphere of its union is exactly the union
    // of the segment sweeps. No sampled-interior approximation or curve-to-chord inflation.
    for (std::size_t index = 1; index < rail.size(); ++index) {
        if (!collision.permitsSegment(rail[index - 1], rail[index], agentRadius)
            || (transition.bidirectional
                && !collision.permitsSegment(rail[index], rail[index - 1], agentRadius)))
            return false;
    }
    return collision.stamp() == stamp;
}
} // namespace beyond_the_stars
